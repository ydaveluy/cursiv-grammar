#include "cto/CtoRenameProvider.hpp"

#include <string>
#include <utility>

#include "cto/ast.hpp"
#include "cursiv/references/References.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace cto {
namespace {

// Where the last part of the dotted name in `span` starts.
cursiv::TextOffset lastPart(const cursiv::Cst& cst, cursiv::TextRange span) {
  const auto& leaf = cst[cst.leafAfter(span.end - 1)];
  return leaf.begin +
         static_cast<cursiv::TextOffset>(cst.text(leaf).rfind('.') + 1);
}

}  // namespace

std::optional<cursiv::Range> CtoRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto& text = document.textDocument();
  const auto found = services.references->findDeclarations(
      document, text.offsetAt(position, token), token);
  const auto* const type =
      found ? cursiv::ast_cast<ast::Declaration>(found.targets.front())
            : nullptr;
  if (type == nullptr)
    return DefaultRenameProvider::prepareRename(document, position, token);
  const auto begin = lastPart(document.parseResult.cst(), found.span);
  const auto end = found.span.end;
  // An alias is not the name of the type.
  if (text.getText().substr(begin, end - begin) != type->name)
    return std::nullopt;
  return text.rangeAt(begin, end, token);
}

std::optional<cursiv::lsp::WorkspaceEdit> CtoRenameProvider::rename(
    const cursiv::Document& document, cursiv::Position position,
    std::string_view newName, const cursiv::CancellationToken& token) const {
  if (!prepareRename(document, position, token)) return std::nullopt;
  return DefaultRenameProvider::rename(document, position, newName, token);
}

std::vector<CtoRenameProvider::RenameSite> CtoRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  const auto* const type = cursiv::ast_cast<ast::Declaration>(targets.front());
  if (type == nullptr)
    return DefaultRenameProvider::renameSites(targets, newName, token);
  std::vector<RenameSite> sites;
  for (const auto& row : services.references->findReferences(
           targets, {true, cursiv::kNoDocument}, token)) {
    cursiv::throwIfCancelled(token);
    const auto source = shared.documents->getDocument(row.sourceDocumentId);
    if (!source) continue;
    const auto& cst = source->parseResult.cst();
    std::string name(
        cst.text().substr(row.sourceBegin, row.sourceEnd - row.sourceBegin));
    const auto begin =
        lastPart(cst, {row.sourceBegin, row.sourceEnd}) - row.sourceBegin;
    if (std::string_view(name).substr(begin) != type->name) continue;
    name.replace(begin, name.npos, newName);
    sites.push_back(
        {source->id, {row.sourceBegin, row.sourceEnd}, std::move(name)});
  }
  return sites;
}

}  // namespace cto
