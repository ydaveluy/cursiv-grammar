#include "refal/references/RefalScopeComputation.hpp"

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "refal/ast.hpp"

namespace refal {

// The built-in functions are exported through these lists.
void RefalScopeComputation::addExportedSymbol(
    cursiv::AstNode& node, std::vector<cursiv::AstNodeDescription>& exported,
    const cursiv::Document& document) const {
  DefaultScopeComputation::addExportedSymbol(node, exported, document);
  if (const auto* const list = cursiv::ast_cast<ast::ExternalDecl>(&node))
    for (auto* const name : list->names)
      DefaultScopeComputation::addExportedSymbol(*name, exported, document);
}

void RefalScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (const auto* const external = cursiv::ast_cast<ast::ExternalName>(&node))
    symbols.add(document.parseResult.value,
                cursiv::describe(node, external->name, document.id));
  else
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
}

}  // namespace refal
