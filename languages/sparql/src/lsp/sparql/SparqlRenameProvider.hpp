#pragma once

#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace sparql {

// Renames a prefix without its colon, which stays in the text.
class SparqlRenameProvider final : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

  [[nodiscard]] std::optional<cursiv::Range> prepareRename(
      const cursiv::Document& document, cursiv::Position position,
      const cursiv::CancellationToken& token) const override;

 protected:
  [[nodiscard]] std::vector<RenameSite> renameSites(
      std::span<const cursiv::AstNode* const> targets, std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace sparql
