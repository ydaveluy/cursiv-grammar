#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace mckeemanform {

// A file sees its own names only.
class MckeemanFormScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace mckeemanform
