#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace cobol85 {

// Names ignore case. A name links to its last item above the use, except
// DEPENDING ON, whose item may stand below.
class Cobol85ScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override;

 protected:
  bool isCaseSensitive(const cursiv::ReferenceInfo&) const noexcept override {
    return false;
  }
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace cobol85
