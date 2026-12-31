#include "bison/references/BisonScopeComputation.hpp"

#include <array>
#include <cstddef>
#include <string_view>
#include <unordered_set>

#include "bison/ast.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"

namespace bison {

cursiv::LocalSymbols BisonScopeComputation::collectLocalSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  // From the first choice to the last: the rules, the `%token` lists, the other
  // lists, and the tokens that only `%prec` names.
  std::array<std::vector<cursiv::AstNodeDescription>, 4> choices;
  const auto add = [&](std::size_t choice, cursiv::AstNode& node,
                       std::string_view name) {
    if (!name.empty())
      choices[choice].push_back(cursiv::describe(node, name, document.id));
  };
  for (cursiv::AstNode* const node : document.parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    if (const auto* const rule = cursiv::ast_cast<ast::Production>(node)) {
      add(0, *node, rule->name);
    } else if (const auto* const list =
                   cursiv::ast_cast<ast::SymbolDecl>(node)) {
      const bool tokens = list->kind == "%token" || list->kind == "%term";
      for (const auto* const group : list->groups)
        for (auto* const symbol : group->symbols) {
          add(tokens ? 1 : 2, *symbol, symbol->name);
          add(1, *symbol, symbol->alias);
        }
    } else if (const auto* const misc = cursiv::ast_cast<ast::RhsMisc>(node);
               misc && misc->symbol) {
      add(3, *node, misc->symbol->symbol.refText);
    }
  }

  cursiv::LocalSymbols::Builder symbols;
  std::unordered_set<std::string_view> names;
  for (const auto& choice : choices)
    for (const auto& entry : choice)
      if (names.insert(entry.name).second)
        symbols.add(document.parseResult.value, entry);
  return symbols.build();
}

void BisonScopeComputation::addExportedSymbol(
    cursiv::AstNode& node, std::vector<cursiv::AstNodeDescription>& exported,
    const cursiv::Document& document) const {
  DefaultScopeComputation::addExportedSymbol(node, exported, document);
  if (const auto* const list = cursiv::ast_cast<ast::SymbolDecl>(&node))
    for (const auto* const group : list->groups)
      for (auto* const symbol : group->symbols)
        if (!symbol->name.starts_with('\''))
          DefaultScopeComputation::addExportedSymbol(*symbol, exported,
                                                     document);
}

}  // namespace bison
