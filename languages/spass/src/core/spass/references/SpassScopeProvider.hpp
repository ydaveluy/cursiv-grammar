#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace spass {

// A formula names a predicate or a sort, an argument a function or a variable,
// and a label of a proof nothing.
class SpassScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace spass
