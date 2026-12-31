#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace refal {

// A file sees its own functions, then the built-in ones.
class RefalScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace refal
