#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace asn {

// Exports each assignment and imported name as `Module.name`, for the modules
// that import it. A module also holds the names of its `IMPORTS`.
class AsnScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace asn
