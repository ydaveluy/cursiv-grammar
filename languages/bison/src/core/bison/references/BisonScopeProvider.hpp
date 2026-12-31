#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace bison {

// A grammar sees its own symbols, then the predefined tokens: never the symbols
// of another file.
class BisonScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;
};

}  // namespace bison
