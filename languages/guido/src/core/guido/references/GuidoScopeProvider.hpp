#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace guido {

// A score sees its own variables only; of two of one name, the last counts.
class GuidoScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
    const cursiv::AstNodeDescription* last = nullptr;
    (void)visitScopeEntries(reference, name,
                            [&](const cursiv::AstNodeDescription& entry) {
                              last = &entry;
                              return true;
                            });
    return last;
  }

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace guido
