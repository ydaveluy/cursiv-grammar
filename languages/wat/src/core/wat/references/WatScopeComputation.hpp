#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "wat/ast.hpp"

namespace wat {

// The label of a block is visible inside that block only, the name of an
// import beside the import.
class WatScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    const auto* instr = cursiv::ast_cast<ast::Instr>(&node);
    if (instr) {
      if (!instr->name.empty())
        symbols.add(&node, cursiv::describe(node, instr->name, document.id));
    } else if (cursiv::ast_cast<ast::Import>(node.parent) &&
               !cursiv::ast_cast<ast::Binding>(&node)) {
      auto* declared = cursiv::ast_cast<ast::Declaration>(&node);
      symbols.add(node.parent->parent,
                  cursiv::describe(node, declared->name, document.id));
    } else {
      DefaultScopeComputation::addLocalSymbol(node, document, symbols);
    }
  }
};

}  // namespace wat
