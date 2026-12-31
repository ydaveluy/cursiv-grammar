#include "flatbuffers/FlatbuffersRenameProvider.hpp"

#include <string>
#include <utility>

#include "cursiv/references/References.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace flatbuffers {

std::optional<cursiv::Range> FlatbuffersRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto& text = document.textDocument();
  const auto found = services.references->findDeclarations(
      document, text.offsetAt(position, token), token);
  auto [begin, end] = found.span;
  if (begin >= end) return std::nullopt;
  // A use of a type may have a namespace.
  if (found) begin += text.getText().substr(begin, end - begin).rfind('.') + 1;
  return text.rangeAt(begin, end, token);
}

std::vector<FlatbuffersRenameProvider::RenameSite>
FlatbuffersRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  std::vector<RenameSite> sites;
  for (const auto& row : services.references->findReferences(
           targets, {true, cursiv::kNoDocument}, token)) {
    cursiv::throwIfCancelled(token);
    const auto source = shared.documents->getDocument(row.sourceDocumentId);
    if (!source) continue;
    std::string name(source->textDocument().getText().substr(
        row.sourceBegin, row.sourceEnd - row.sourceBegin));
    const auto begin = name.rfind('.') + 1;
    name.replace(begin, name.npos, newName);
    sites.push_back(
        {source->id, {row.sourceBegin, row.sourceEnd}, std::move(name)});
  }
  return sites;
}

}  // namespace flatbuffers
