#pragma once

#include <string_view>
#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pf/ast.hpp"

namespace pf {

// An include is exported under the name of the file it reads.
class PfScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addExportedSymbol(cursiv::AstNode& node,
                         std::vector<cursiv::AstNodeDescription>& exported,
                         const cursiv::Document& document) const override {
    if (const auto* include = cursiv::ast_cast<ast::Include>(&node)) {
      const std::string_view path = include->file;
      exported.push_back(cursiv::describe(
          node, path.substr(path.rfind('/') + 1), document.id));
    } else {
      DefaultScopeComputation::addExportedSymbol(node, exported, document);
    }
  }
};

}  // namespace pf
