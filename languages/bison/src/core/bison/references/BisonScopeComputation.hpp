#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace bison {

// The whole file sees each symbol once, under the declaration its uses link to.
class BisonScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  cursiv::LocalSymbols collectLocalSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  // Exports the rules and the listed symbols, except the character literals.
  void addExportedSymbol(cursiv::AstNode& node,
                         std::vector<cursiv::AstNodeDescription>& exported,
                         const cursiv::Document& document) const override;
};

}  // namespace bison
