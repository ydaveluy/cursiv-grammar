#include "cobol85/references/Cobol85ScopeComputation.hpp"

#include "cobol85/ast.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"

namespace cobol85 {

void Cobol85ScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const item = cursiv::ast_cast<const ast::DataItem>(&node);
  if (item != nullptr && !item->name.empty() &&
      (cursiv::ast_cast<const ast::FileDescription>(item->parent) != nullptr ||
       cursiv::ast_cast<const ast::CommunicationEntry>(item->parent) !=
           nullptr)) {
    symbols.add(item->parent->parent,
                cursiv::describe(node, item->name, document.id));
    return;
  }
  DefaultScopeComputation::addLocalSymbol(node, document, symbols);
}

}  // namespace cobol85
