#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "pf/ast.hpp"

namespace pf {

// A file sees its own names only. A `$name` means the last macro of that name
// set above it; a table may be declared anywhere.
class PfScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
    if (!cursiv::ast_cast<ast::MacroRef>(reference.container))
      return DefaultScopeProvider::getScopeEntry(reference, name);
    const cursiv::AstNodeDescription* last = nullptr;
    (void)visitScopeEntries(reference, name,
                            [&](const cursiv::AstNodeDescription& entry) {
                              last = &entry;
                              return true;
                            });
    return last;
  }

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    if (!cursiv::ast_cast<ast::MacroRef>(reference.container)) return true;
    // A node made for completion has no place of its own.
    const cursiv::AstNode* use = reference.container;
    while (use->cstNodeId == cursiv::kNoNode && use->parent) use = use->parent;
    return target.symbolId < use->cstNodeId;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace pf
