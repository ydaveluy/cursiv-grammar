#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace langium {

// An inferred type, `infers X` or `{infer X}`, belongs to the whole grammar.
class LangiumScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace langium
