#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace kquery {

// Arrays belong to the whole file, labels to their query.
class KqueryScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] cursiv::LocalSymbols collectLocalSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace kquery
