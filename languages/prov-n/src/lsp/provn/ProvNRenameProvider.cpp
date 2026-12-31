#include "provn/ProvNRenameProvider.hpp"

#include "cursiv/references/References.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace provn {

std::optional<cursiv::Range> ProvNRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  auto range = DefaultRenameProvider::prepareRename(document, position, token);
  if (!range) return range;
  // The box of a resolved prefix leaves its colon out.
  const auto& text = document.textDocument();
  const auto found = services.references->findDeclarations(
      document, text.offsetAt(position, token), token);
  if (found && text.getText()[found.span.end - 1] == ':')
    --range->end.character;
  return range;
}

std::vector<ProvNRenameProvider::RenameSite> ProvNRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  if (newName.ends_with(':')) newName.remove_suffix(1);
  auto sites = DefaultRenameProvider::renameSites(targets, newName, token);
  for (auto& site : sites) {
    const auto source = shared.documents->getDocument(site.document);
    if (source && source->textDocument().getText()[site.span.end - 1] == ':')
      site.text += ':';
  }
  return sites;
}

}  // namespace provn
