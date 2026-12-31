#include "turtledoc/TurtleDocRenameProvider.hpp"

#include <string>

#include "cursiv/references/References.hpp"
#include "cursiv/workspace/Document.hpp"

namespace turtledoc {

std::optional<cursiv::Range> TurtleDocRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  auto range = DefaultRenameProvider::prepareRename(document, position, token);
  // The box of a resolved prefix leaves its colon out, unless it is all.
  if (range && range->end.character > range->start.character + 1 &&
      services.references->findDeclarations(
          document, document.textDocument().offsetAt(position, token), token))
    --range->end.character;
  return range;
}

std::vector<TurtleDocRenameProvider::RenameSite>
TurtleDocRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  if (newName.ends_with(':')) newName.remove_suffix(1);
  return DefaultRenameProvider::renameSites(targets, std::string(newName) + ':',
                                            token);
}

}  // namespace turtledoc
