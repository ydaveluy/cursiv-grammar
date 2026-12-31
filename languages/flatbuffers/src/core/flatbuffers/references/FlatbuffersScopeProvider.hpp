#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "flatbuffers/CoreServices.hpp"

namespace flatbuffers {

// A name is read in the namespace of its place, then in each one around it,
// among the types declared before it and those of what the file includes.
class FlatbuffersScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit FlatbuffersScopeProvider(const FlatbuffersCoreServices& services)
      : DefaultScopeProvider(services), _includes(*services.includes) {}

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  const FlatbuffersIncludes& _includes;
};

}  // namespace flatbuffers
