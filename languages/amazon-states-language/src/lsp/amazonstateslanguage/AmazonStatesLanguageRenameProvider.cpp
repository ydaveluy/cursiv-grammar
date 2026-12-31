#include "amazonstateslanguage/AmazonStatesLanguageRenameProvider.hpp"

#include <string>

#include "cursiv/utils/JsonValue.hpp"

namespace amazonstateslanguage {

std::optional<cursiv::lsp::WorkspaceEdit>
AmazonStatesLanguageRenameProvider::rename(
    const cursiv::Document& document, cursiv::Position position,
    std::string_view newName, const cursiv::CancellationToken& token) const {
  return DefaultRenameProvider::rename(
      document, position,
      newName.starts_with('"') ? std::string(newName)
                               : cursiv::JsonValue(newName).toJsonString(),
      token);
}

}  // namespace amazonstateslanguage
