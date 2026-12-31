#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "scotty/ast.hpp"

namespace scotty {

// A file sees its own names only. A function reads its parameter but no
// variable; other code reads the last assignment above it.
// Completion at a new name offers every variable that begins above it.
class ScottyScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
    const cursiv::AstNodeDescription* found = nullptr;
    (void)visitScopeEntries(
        reference, name, [&](const cursiv::AstNodeDescription& entry) {
          found = &entry;
          return entry.type == &cursiv::kAstTypeTag<ast::VarAssign>;
        });
    return found;
  }

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    if (target.type != &cursiv::kAstTypeTag<ast::VarAssign>) return true;
    // A node made for completion has no number: its parent stands for it.
    const cursiv::AstNode* use = reference.container;
    if (use->cstNodeId == cursiv::kNoNode)
      return reference.getDocument()->parseResult.cst().subtreeBegin(
                 target.symbolId) <= use->parent->cstNodeId;
    if (target.symbolId >= use->cstNodeId) return false;
    for (; use; use = use->parent)
      if (cursiv::ast_cast<ast::FnDef>(use)) return false;
    return true;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace scotty
