#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "objc/references/ObjcScopeComputation.hpp"

namespace objc {

// A `goto` sees the labels of its own function, method or block literal only.
class ObjcScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const cursiv::AstNode* body = reference.container;
    while (body != nullptr && !isFunctionBody(*body)) body = body->parent;
    return body == nullptr ||
           reference.getDocument()->parseResult.cst().contains(body->cstNodeId,
                                                               target.symbolId);
  }
};

}  // namespace objc
