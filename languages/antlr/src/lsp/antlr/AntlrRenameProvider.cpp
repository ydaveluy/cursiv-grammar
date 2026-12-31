#include "antlr/AntlrRenameProvider.hpp"

#include "antlr/ast.hpp"
#include "cursiv/references/References.hpp"
#include "cursiv/workspace/Document.hpp"

namespace antlr {

std::optional<cursiv::Range> AntlrRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto found = services.references->findDeclarations(
      document, document.textDocument().offsetAt(position, token), token);
  if (found && cursiv::ast_cast<ast::Grammar>(found.targets.front()))
    return std::nullopt;
  return DefaultRenameProvider::prepareRename(document, position, token);
}

std::optional<cursiv::lsp::WorkspaceEdit> AntlrRenameProvider::rename(
    const cursiv::Document& document, cursiv::Position position,
    std::string_view newName, const cursiv::CancellationToken& token) const {
  if (!prepareRename(document, position, token)) return std::nullopt;
  return DefaultRenameProvider::rename(document, position, newName, token);
}

}  // namespace antlr
