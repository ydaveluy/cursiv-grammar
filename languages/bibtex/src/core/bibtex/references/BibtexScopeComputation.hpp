#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace bibtex {

// An `@string` name is visible in its whole file, not in its command alone, and
// to the other files.
class BibtexScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& cancelToken) const override;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace bibtex
