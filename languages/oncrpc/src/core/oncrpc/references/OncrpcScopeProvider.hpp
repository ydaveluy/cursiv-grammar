#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace oncrpc {

// A file sees its own names only. `struct`, `union` or `enum` before a name
// asks for that kind of type.
class OncrpcScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace oncrpc
