#include "oncrpc/references/OncrpcScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "oncrpc/ast.hpp"

namespace oncrpc {

void OncrpcScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (cursiv::ast_cast<ast::ValueDecl>(&node) &&
      !cursiv::ast_cast<ast::TypedefDef>(node.parent))
    return;
  if (const auto name = services.nameProvider->getName(node);
      name && !name->empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, *name, document.id));
}

}  // namespace oncrpc
