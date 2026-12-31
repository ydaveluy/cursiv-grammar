#pragma once

#include <optional>
#include <string_view>

#include "cursiv/navigation/DefaultRenameProvider.hpp"

namespace amazonstateslanguage {

// A state name is a JSON string: a new name typed without quotes gets them.
class AmazonStatesLanguageRenameProvider final
    : public cursiv::DefaultRenameProvider {
 public:
  using DefaultRenameProvider::DefaultRenameProvider;

  [[nodiscard]] std::optional<cursiv::lsp::WorkspaceEdit> rename(
      const cursiv::Document& document, cursiv::Position position,
      std::string_view newName,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace amazonstateslanguage
