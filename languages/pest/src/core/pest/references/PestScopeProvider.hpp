#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace pest {

// A grammar sees its own rules, then the built-in ones: never the rules of
// another file.
class PestScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace pest
