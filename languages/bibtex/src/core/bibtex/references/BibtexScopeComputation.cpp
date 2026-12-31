#include "bibtex/references/BibtexScopeComputation.hpp"

#include "bibtex/ast.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"

namespace bibtex {

std::vector<cursiv::AstNodeDescription>
BibtexScopeComputation::collectExportedSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  std::vector<cursiv::AstNodeDescription> exported;
  if (const auto* const file =
          cursiv::ast_cast<ast::Document>(document.parseResult.value))
    for (const auto* declaration : file->declarations) {
      cursiv::throwIfCancelled(token);
      if (const auto* const strings =
              cursiv::ast_cast<ast::StringDef>(declaration))
        for (auto* macro : strings->fields)
          addExportedSymbol(*macro, exported, document);
    }
  return exported;
}

void BibtexScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const macro = cursiv::ast_cast<ast::StringMacro>(&node);
  if (macro && !macro->name.empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, macro->name, document.id));
}

}  // namespace bibtex
