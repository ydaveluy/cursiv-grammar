#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace bibtex {

// A name is the last `@string` above the use, in any case, and has no value
// inside its own definition. When the file has none, another file's serves.
class BibtexScopeProvider final : public cursiv::DefaultScopeProvider {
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

}  // namespace bibtex
