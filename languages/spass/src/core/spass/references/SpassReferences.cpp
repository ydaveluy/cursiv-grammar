#include "spass/references/SpassReferences.hpp"

#include "cursiv/workspace/Document.hpp"
#include "spass/ast.hpp"

namespace spass {

std::vector<const cursiv::AstNode*> SpassReferences::getSelfNodes(
    const cursiv::AstNode& node, const cursiv::CancellationToken&) const {
  const auto* const symbol = cursiv::ast_cast<ast::PredicateSpec>(&node);
  if (!symbol) return {};
  const auto& document = *node.getDocument();
  std::vector<const cursiv::AstNode*> entries;
  (void)document.localSymbols.visitNamed(
      document.parseResult.value, {symbol->name, true},
      [&](const cursiv::AstNodeDescription& entry) {
        if (cursiv::ast_cast<ast::PredicateSpec>(entry.node))
          entries.push_back(entry.node);
        return true;
      });
  return entries;
}

}  // namespace spass
