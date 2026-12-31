#include "restructuredtext/references/RestructuredtextScopeComputation.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "restructuredtext/ast.hpp"

namespace restructuredtext {

void RestructuredtextScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  if (!cursiv::ast_cast<ast::Target>(&node))
    return DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  if (const auto name = services.nameProvider->getName(node);
      name && !name->empty())
    symbols.add(document.parseResult.value,
                cursiv::describe(node, *name, document.id));
}

}  // namespace restructuredtext
