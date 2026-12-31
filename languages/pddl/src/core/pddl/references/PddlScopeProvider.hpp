#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace pddl {

// Names ignore case. A domain sees its own names; a problem also sees those of
// the domain it names: of its own folder first, then with the closest URI.
class PddlScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isCaseSensitive(const cursiv::ReferenceInfo&) const noexcept override {
    return false;
  }
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;
};

}  // namespace pddl
