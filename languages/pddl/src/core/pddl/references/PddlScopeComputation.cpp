#include "pddl/references/PddlScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pddl/ast.hpp"

namespace pddl {

void PddlScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (!cursiv::ast_cast<ast::Symbol>(&node))
    return DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  const cursiv::AstNode* scope = node.parent;
  while (cursiv::ast_cast<ast::TypedGroup>(scope) ||
         cursiv::ast_cast<ast::TypedList>(scope) ||
         cursiv::ast_cast<ast::FunctionGroup>(scope))
    scope = scope->parent;
  if (const auto name = services.nameProvider->getName(node))
    symbols.add(scope, cursiv::describe(node, *name, document.id));
}

}  // namespace pddl
