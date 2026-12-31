#pragma once

#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace cto {

// Renames a type where its own name is written, the last part in
// `import namespace.Type`. Its aliases stay.
class CtoRenameProvider final : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

  [[nodiscard]] std::optional<cursiv::Range> prepareRename(
      const cursiv::Document& document, cursiv::Position position,
      const cursiv::CancellationToken& token) const override;
  // Refused where `prepareRename` is, as on an alias.
  [[nodiscard]] std::optional<cursiv::lsp::WorkspaceEdit> rename(
      const cursiv::Document& document, cursiv::Position position,
      std::string_view newName,
      const cursiv::CancellationToken& token) const override;

 protected:
  [[nodiscard]] std::vector<RenameSite> renameSites(
      std::span<const cursiv::AstNode* const> targets, std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace cto
