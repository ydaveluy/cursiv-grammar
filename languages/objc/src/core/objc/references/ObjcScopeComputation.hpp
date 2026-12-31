#pragma once

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace objc {

// Whether `node` has labels of its own.
bool isFunctionBody(const cursiv::AstNode& node);

// A label belongs to its function, method or block literal, or to the block
// that declares it with `__label__`.
class ObjcScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using cursiv::DefaultScopeComputation::DefaultScopeComputation;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace objc
