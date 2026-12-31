#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace oncrpc {

// Types and constants belong to the whole file, wherever they are written. A
// `typedef` declares a type; members and arguments declare nothing.
class OncrpcScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace oncrpc
