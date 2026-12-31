#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace pddl {

// A declaration is visible in the construct that lists it: a domain, a
// problem, an action, a quantifier or a predicate.
class PddlScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace pddl
