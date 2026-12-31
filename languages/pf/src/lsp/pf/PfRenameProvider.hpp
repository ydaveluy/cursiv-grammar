#pragma once

#include <span>
#include <string_view>
#include <vector>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace pf {

// Renaming a macro renames every `$name` written in its file, linked or not.
class PfRenameProvider final : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

 protected:
  [[nodiscard]] std::vector<RenameSite> renameSites(
      std::span<const cursiv::AstNode* const> targets, std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace pf
