#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "flowmatic/ast.hpp"

namespace flowmatic {

class FlowmaticScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  // A file letter is known to the whole program, not to its statement only.
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    const auto* const file = cursiv::ast_cast<ast::FileBinding>(&node);
    if (file && !file->name.empty())
      symbols.add(document.parseResult.value,
                  cursiv::describe(node, file->name, document.id));
    else
      DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
};

}  // namespace flowmatic
