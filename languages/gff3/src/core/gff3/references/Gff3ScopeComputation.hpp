#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "gff3/ast.hpp"

namespace gff3 {

// The whole file sees the `ID` of every feature, and no other file does.
class Gff3ScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    if (const auto* const id = cursiv::ast_cast<ast::FeatureId>(&node);
        id && !id->name.empty())
      symbols.add(document.parseResult.value,
                  cursiv::describe(node, id->name, document.id));
  }
};

}  // namespace gff3
