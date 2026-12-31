#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace cto {

// A file also exports its namespace, which tells an import whether the
// workspace holds it.
class CtoScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace cto
