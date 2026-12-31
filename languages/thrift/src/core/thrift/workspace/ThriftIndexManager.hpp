#pragma once

#include <unordered_set>
#include <vector>

#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/DefaultIndexManager.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "thrift/ast.hpp"

namespace thrift {

// An enum value links through the typedefs and the fields of its expected type:
// a change also reaches the documents that use those types.
class ThriftIndexManager final : public cursiv::DefaultIndexManager {
  using Ids = std::unordered_set<cursiv::DocumentId>;

 public:
  using DefaultIndexManager::DefaultIndexManager;

  Ids affectedDocuments(const Ids& changed) const override {
    auto affected = DefaultIndexManager::affectedDocuments(changed);
    includeUsers(affected);
    return affected;
  }

  void collectUnresolved(const Ids& changed, Ids& sources) const override {
    DefaultIndexManager::collectUnresolved(changed, sources);
    includeUsers(sources);
  }

 private:
  static bool leadsOn(const cursiv::AstNode* node) {
    return cursiv::ast_cast<ast::TypedefDef>(node) != nullptr ||
           cursiv::ast_cast<ast::StructDef>(node) != nullptr;
  }

  void includeUsers(Ids& documents) const {
    std::vector<cursiv::DocumentId> pending(documents.begin(), documents.end());
    const auto visit = [&](const cursiv::ReferenceDescription& use) {
      if (documents.insert(use.sourceDocumentId).second)
        pending.push_back(use.sourceDocumentId);
      return true;
    };
    while (!pending.empty()) {
      const auto id = pending.back();
      pending.pop_back();
      const auto document = shared.documents->getDocument(id);
      if (!document) continue;
      for (const auto* node : document->parseResult.nodes())
        if (leadsOn(node))
          (void)visitReferences({id, node->cstNodeId}, cursiv::kNoCancel,
                                visit);
    }
  }
};

}  // namespace thrift
