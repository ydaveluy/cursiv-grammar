#include "gff3/references/Gff3References.hpp"

#include "cursiv/workspace/Document.hpp"
#include "gff3/ast.hpp"

namespace gff3 {

std::vector<const cursiv::AstNode*> Gff3References::getSelfNodes(
    const cursiv::AstNode& node, const cursiv::CancellationToken&) const {
  const auto* const id = cursiv::ast_cast<ast::FeatureId>(&node);
  if (!id) return {};
  const auto& document = *node.getDocument();
  std::vector<const cursiv::AstNode*> lines;
  (void)document.localSymbols.visitNamed(
      document.parseResult.value, {id->name, true},
      [&](const cursiv::AstNodeDescription& entry) {
        lines.push_back(entry.node);
        return true;
      });
  return lines;
}

}  // namespace gff3
