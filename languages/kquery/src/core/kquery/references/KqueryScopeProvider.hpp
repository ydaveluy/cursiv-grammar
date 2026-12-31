#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"

namespace kquery {

// A file sees its own names only, each from its declaration up to the next one
// of the same name.
class KqueryScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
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
    const cursiv::AstNode& use = *reference.container;
    if (use.cstNodeId != cursiv::kNoNode)
      return target.symbolId < use.cstNodeId;
    // A node made for completion takes the place of its parent, which may end
    // the declaration just before the caret.
    return reference.getDocument()->parseResult.cst().subtreeBegin(
               target.symbolId) <= use.parent->cstNodeId;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace kquery
