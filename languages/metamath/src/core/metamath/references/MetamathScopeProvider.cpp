#include "metamath/references/MetamathScopeProvider.hpp"

#include <variant>
#include <vector>

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "metamath/ast.hpp"

namespace metamath {

MetamathScopeProvider::Ends MetamathScopeProvider::blockEnds(
    const cursiv::Document& document) {
  Ends ends;
  const auto* database =
      cursiv::ast_cast<ast::Database>(document.parseResult.value);
  if (!database) return ends;
  // The declarations of each open block.
  std::vector<std::vector<const cursiv::AstNode*>> blocks;
  for (const auto& statement : database->stmts)
    std::visit(
        [&](const cursiv::AstNode* node) {
          if (cursiv::ast_cast<ast::ScopeOpen>(node)) {
            blocks.emplace_back();
          } else if (blocks.empty()) {
            return;
          } else if (cursiv::ast_cast<ast::ScopeClose>(node)) {
            for (const auto* declaration : blocks.back())
              ends.emplace(declaration, node->cstNodeId);
            blocks.pop_back();
          } else if (cursiv::ast_cast<ast::FloatingStmt>(node) ||
                     cursiv::ast_cast<ast::EssentialStmt>(node)) {
            blocks.back().push_back(node);
          } else if (const auto* variables =
                         cursiv::ast_cast<ast::VariableStmt>(node)) {
            for (const auto& item : variables->math)
              if (const auto* symbol = std::get_if<ast::Symbol*>(&item))
                blocks.back().push_back(*symbol);
          }
        },
        statement);
  return ends;
}

bool MetamathScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  // A node made for completion has no place of its own.
  const cursiv::AstNode* use = reference.container;
  while (use->cstNodeId == cursiv::kNoNode && use->parent) use = use->parent;
  const auto& document = *reference.getDocument();
  // Ids follow the text, a node after its children: a declaration above the
  // use has a smaller one, the statement or step around it a larger one.
  const bool above = target.symbolId < use->cstNodeId;
  // A step proves a hypothesis, even of a closed block, or its own theorem:
  // completion offers neither.
  if (use == reference.container && cursiv::ast_cast<ast::ProofStep>(use))
    return above || document.parseResult.cst().contains(target.symbolId,
                                                        use->cstNodeId);
  if (!above) return false;
  bool open = true;
  _ends.withValue(
      document.id, [&] { return blockEnds(document); },
      [&](const Ends& ends) {
        const auto end = ends.find(target.node);
        open = end == ends.end() || use->cstNodeId < end->second;
      });
  return open;
}

}  // namespace metamath
