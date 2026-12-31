#pragma once

#include <string_view>
#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "metamath/ast.hpp"

namespace metamath {

// A symbol is seen by the whole database, not by its `$c` or `$v` alone. An
// include is exported under the name of the file it reads.
class MetamathScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addExportedSymbol(cursiv::AstNode& node,
                         std::vector<cursiv::AstNodeDescription>& exported,
                         const cursiv::Document& document) const override {
    if (const auto* include = cursiv::ast_cast<ast::IncludeStmt>(&node)) {
      const std::string_view path = include->filename;
      exported.push_back(cursiv::describe(
          node, path.substr(path.rfind('/') + 1), document.id));
    } else {
      DefaultScopeComputation::addExportedSymbol(node, exported, document);
    }
  }

  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    if (const auto* symbol = cursiv::ast_cast<ast::Symbol>(&node))
      symbols.add(node.parent->parent,
                  cursiv::describe(node, symbol->name, document.id));
    else
      DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
};

}  // namespace metamath
