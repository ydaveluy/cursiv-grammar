#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace pcre {

// A group name is known in the whole pattern, not only inside what holds it.
class PcreScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace pcre
