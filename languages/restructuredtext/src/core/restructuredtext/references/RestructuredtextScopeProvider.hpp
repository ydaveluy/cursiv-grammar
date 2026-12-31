#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace restructuredtext {

// A document sees its own targets only. Names ignore case.
class RestructuredtextScopeProvider final
    : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isCaseSensitive(const cursiv::ReferenceInfo&) const noexcept override {
    return false;
  }
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace restructuredtext
