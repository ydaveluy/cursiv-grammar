#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"

namespace pl0 {

// A name links to the innermost declaration of the kind that begins above it,
// in any letter case.
class Pl0ScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  [[nodiscard]] bool isCaseSensitive(
      const cursiv::ReferenceInfo&) const noexcept override {
    return false;
  }
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    // A node made for completion has the largest id, so it sees every name.
    return reference.getDocument()->parseResult.cst().subtreeBegin(
               target.symbolId) <= reference.container->cstNodeId;
  }
};

}  // namespace pl0
