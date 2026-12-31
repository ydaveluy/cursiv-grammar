#pragma once

#include <unordered_set>
#include <vector>

#include "asn/ast.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/DefaultIndexManager.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace asn {

// The checks read a type through the assignments that give it another name: a
// change also reaches the documents that use those names.
class AsnIndexManager final : public cursiv::DefaultIndexManager {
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
  // Whether `node` names a type that is declared elsewhere, tagged or not.
  static bool leadsOn(const cursiv::AstNode* node) {
    const ast::Type* type = nullptr;
    if (const auto* const named = cursiv::ast_cast<ast::TypeAssignment>(node))
      type = named->type;
    else if (const auto* const generic =
                 cursiv::ast_cast<ast::ParameterizedAssignment>(node))
      type = generic->asType;
    while (const auto* const tag = cursiv::ast_cast<ast::TaggedType>(type))
      type = tag->inner;
    return cursiv::ast_cast<ast::ReferencedType>(type) != nullptr;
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

}  // namespace asn
