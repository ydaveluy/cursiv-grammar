#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "sparql/ast.hpp"

namespace sparql {

// A prefix, declared in the prologue, is visible in the whole query.
class SparqlScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    if (const auto* const decl = cursiv::ast_cast<ast::PrefixDecl>(&node))
      symbols.add(document.parseResult.value,
                  cursiv::describe(node, decl->name, document.id));
  }
};

}  // namespace sparql
