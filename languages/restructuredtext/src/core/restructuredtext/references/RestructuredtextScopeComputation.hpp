#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace restructuredtext {

// A target is seen by the whole document, however deep its block is.
class RestructuredtextScopeComputation final
    : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace restructuredtext
