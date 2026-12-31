#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace javacc {

// The whole file sees a token label, wherever its regular expression stands.
class JavaccScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace javacc
