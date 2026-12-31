#include "spass/references/SpassScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "spass/ast.hpp"

namespace spass {

void SpassScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const cursiv::AstNode* scope = node.parent;
  if (cursiv::ast_cast<ast::SymSpec>(&node))
    scope = document.parseResult.value;
  else if (cursiv::ast_cast<ast::VarDecl>(&node))
    while (cursiv::ast_cast<ast::AppTerm>(scope) ||
           cursiv::ast_cast<ast::TermList>(scope))
      scope = scope->parent;
  else
    return DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  if (const auto name = services.nameProvider->getName(node))
    symbols.add(scope, cursiv::describe(node, *name, document.id));
}

}  // namespace spass
