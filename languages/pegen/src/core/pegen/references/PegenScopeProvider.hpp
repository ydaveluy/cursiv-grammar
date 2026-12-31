#pragma once

#include <string>
#include <vector>

#include "cursiv/references/DefaultScopeProvider.hpp"

namespace pegen {

// The URIs of the files that the `@include` lines of `document` name.
[[nodiscard]] std::vector<std::string> includedFiles(
    const cursiv::Document& document);

// A file sees its own rules, those of the files that it includes and those of
// the file that includes it.
class PegenScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
};

}  // namespace pegen
