#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace spass {

// A symbol is visible in the whole file, a variable in its quantifier.
class SpassScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace spass
