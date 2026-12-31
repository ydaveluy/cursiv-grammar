#pragma once

#include "antlr/ast.hpp"
#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"

namespace antlr {

// Declares the rules of a mode in the grammar, so that all of it sees them.
class AntlrScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    const auto* const rule = cursiv::ast_cast<ast::LexerRule>(&node);
    if (rule && !rule->name.empty() &&
        cursiv::ast_cast<ast::Mode>(rule->parent))
      symbols.add(rule->parent->parent,
                  cursiv::describe(node, rule->name, document.id));
    else
      DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
};

}  // namespace antlr
