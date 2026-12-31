#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "langium/CoreServices.hpp"

namespace langium {

// A grammar sees its own names, then those of the files it imports. A rule that
// infers no type of its own name is no type.
class LangiumScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit LangiumScopeProvider(const LangiumCoreServices& services)
      : DefaultScopeProvider(services), _imports(*services.imports) {}

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  const LangiumImports& _imports;
};

}  // namespace langium
