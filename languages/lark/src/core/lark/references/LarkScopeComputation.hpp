#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace lark {

// The whole file sees the names of `%declare`, `%import` and `%override`.
class LarkScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace lark
