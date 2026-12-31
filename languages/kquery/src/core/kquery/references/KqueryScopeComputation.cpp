#include "kquery/references/KqueryScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/workspace/Document.hpp"
#include "kquery/ast.hpp"

namespace kquery {

cursiv::LocalSymbols KqueryScopeComputation::collectLocalSymbols(
    const cursiv::Document& document,
    const cursiv::CancellationToken& token) const {
  cursiv::LocalSymbols::Builder symbols;
  auto* const root = document.parseResult.value;
  if (const auto* const file = cursiv::ast_cast<ast::Document>(root))
    for (ast::TranslationUnit* const unit : file->units) {
      cursiv::throwIfCancelled(token);
      if (const auto* const array = cursiv::ast_cast<ast::ArrayDecl>(unit))
        symbols.add(root, cursiv::describe(*unit, array->name, document.id));
      else
        cursiv::visitAllContents(
            *services.astReflection, *unit, [&](cursiv::AstNode& node) {
              if (const auto name = services.nameProvider->getName(node);
                  name && !name->empty())
                symbols.add(unit, cursiv::describe(node, *name, document.id));
            });
    }
  return symbols.build();
}

}  // namespace kquery
