#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "lolcode/ast.hpp"

namespace lolcode {

// A file sees its own names only, each below its declaration.
class LolcodeScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    // A node made for completion takes the place of its parent, which may be
    // the declaration just before the caret.
    const cursiv::AstNode* use = reference.container;
    const auto& cst = reference.getDocument()->parseResult.cst();
    const bool made = use->cstNodeId == cursiv::kNoNode;
    if (made) use = use->parent;
    const auto at = made ? use->cstNodeId : cst.subtreeBegin(use->cstNodeId);
    // A variable exists after its initial value; a function or a parameter
    // after its name.
    if (cursiv::ast_cast<ast::Declaration>(target.node)
            ? target.symbolId <= at
            : cst.subtreeBegin(target.symbolId) <= at)
      return true;
    // A function body runs later: it sees what is declared outside it.
    for (; use; use = use->parent)
      if (cursiv::ast_cast<ast::FuncDecl>(use))
        return !cst.contains(use->cstNodeId, target.symbolId);
    return false;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace lolcode
