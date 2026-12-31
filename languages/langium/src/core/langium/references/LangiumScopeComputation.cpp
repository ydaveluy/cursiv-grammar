#include "langium/references/LangiumScopeComputation.hpp"

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "langium/ast.hpp"

namespace langium {

std::vector<cursiv::AstNodeDescription>
LangiumScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  auto exported =
      DefaultScopeComputation::collectExportedSymbols(document, token);
  for (cursiv::AstNode* const node : document.parseResult.nodes())
    if (cursiv::ast_cast<ast::InferredType>(node))
      addExportedSymbol(*node, exported, document);
  return exported;
}

void LangiumScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const type = cursiv::ast_cast<ast::InferredType>(&node);
  if (type && !type->name.empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, type->name, document.id));
  else
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
}

}  // namespace langium
