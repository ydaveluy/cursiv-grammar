#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace flatbuffers {

// Every declaration is known by its full name, as in `namespace.Name`.
class FlatbuffersScopeComputation final
    : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  // The full names are all a reference needs.
  void addLocalSymbol(cursiv::AstNode&, const cursiv::Document&,
                      cursiv::LocalSymbols::Builder&) const override {}
};

}  // namespace flatbuffers
