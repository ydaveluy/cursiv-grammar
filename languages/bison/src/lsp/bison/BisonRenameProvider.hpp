#pragma once

#include <span>
#include <string_view>
#include <vector>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace bison {

// Renames a symbol where its name is written: a string that stands for the
// token keeps its text.
class BisonRenameProvider final : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

 protected:
  std::vector<RenameSite> renameSites(
      std::span<const cursiv::AstNode* const> targets, std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace bison
