#include "lark/LarkRenameProvider.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/references/References.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "lark/ast.hpp"

namespace lark {
namespace {

// Whether an `%import` without `->` takes the name of `targets`.
bool imported(std::span<const cursiv::AstNode* const> targets) {
  // The targets share one name, and a template parameter stands alone.
  if (targets.empty() ||
      cursiv::ast_cast<ast::Declaration>(targets.front()->parent))
    return false;
  const auto* const document = targets.front()->getDocument();
  const auto name = document->language->nameProvider->getName(*targets.front());
  // Every declaration counts: `%override` takes the links from an `%import`.
  return !document->localSymbols.visitNamed(
      document->parseResult.value, {*name, true},
      [](const cursiv::AstNodeDescription& entry) {
        const auto* const import =
            cursiv::ast_cast<ast::ImportStmt>(entry.node->parent);
        return !import || !import->symbol.empty();
      });
}

}  // namespace

std::optional<cursiv::Range> LarkRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto found = services.references->findDeclarations(
      document, document.textDocument().offsetAt(position, token), token);
  if (imported(found.targets)) return std::nullopt;
  return DefaultRenameProvider::prepareRename(document, position, token);
}

std::vector<LarkRenameProvider::RenameSite> LarkRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  if (imported(targets)) return {};
  return DefaultRenameProvider::renameSites(targets, newName, token);
}

}  // namespace lark
