#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace cobol85 {

// The items of a file or communication description are names of the whole data
// division.
class Cobol85ScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using cursiv::DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace cobol85
