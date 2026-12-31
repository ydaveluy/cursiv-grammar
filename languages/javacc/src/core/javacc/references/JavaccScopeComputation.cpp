#include "javacc/references/JavaccScopeComputation.hpp"

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "javacc/ast.hpp"

namespace javacc {

void JavaccScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const token = cursiv::ast_cast<ast::ComplexRegex>(&node);
  if (!token)
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  else if (!token->name.empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, token->name, document.id));
}

}  // namespace javacc
