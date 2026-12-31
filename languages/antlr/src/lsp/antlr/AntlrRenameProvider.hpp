#pragma once

#include <optional>
#include <string_view>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace antlr {

// Refuses to rename a grammar: its name is also the name of its file.
class AntlrRenameProvider final : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

  [[nodiscard]] std::optional<cursiv::Range> prepareRename(
      const cursiv::Document& document, cursiv::Position position,
      const cursiv::CancellationToken& token) const override;

  [[nodiscard]] std::optional<cursiv::lsp::WorkspaceEdit> rename(
      const cursiv::Document& document, cursiv::Position position,
      std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace antlr
