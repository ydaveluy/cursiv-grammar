#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/utils/DocumentCache.hpp"

namespace yara {

// A rule is known from its header down and is never the object of a `.`, a
// call or an index. The rules of included files come before those of others.
class YaraScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit YaraScopeProvider(const cursiv::CoreServices& services)
      : DefaultScopeProvider(services),
        _includes(shared, cursiv::DocumentState::Linked) {}

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  cursiv::DocumentCache<std::vector<cursiv::DocumentId>> _includes;
};

}  // namespace yara
