#include "lark/references/LarkScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "lark/ast.hpp"

namespace lark {

void LarkScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const parent = node.parent;
  const auto* const statement = cursiv::ast_cast<ast::OverrideStmt>(parent);
  // `%extend` adds to a definition and declares nothing.
  if (statement && statement->extend) return;
  const auto name = services.nameProvider->getName(node);
  if (name && !name->empty() &&
      (statement || cursiv::ast_cast<ast::ImportStmt>(parent) ||
       cursiv::ast_cast<ast::DeclareStmt>(parent))) {
    symbols.add(parent->parent, cursiv::describe(node, *name, document.id));
  } else {
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
}

}  // namespace lark
