#include "pcre/references/PcreScopeComputation.hpp"

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "pcre/ast.hpp"

namespace pcre {

void PcreScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  auto* const group = cursiv::ast_cast<ast::Group>(&node);
  if (group && !group->name.empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, group->name, document.id));
}

}  // namespace pcre
