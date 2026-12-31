#include "refal/RefalRenameProvider.hpp"

#include <algorithm>

#include "cursiv/references/References.hpp"
#include "cursiv/workspace/Document.hpp"
#include "refal/ast.hpp"

namespace refal {
namespace {

bool external(std::span<const cursiv::AstNode* const> targets) {
  return std::ranges::any_of(targets, [](const cursiv::AstNode* target) {
    return cursiv::ast_cast<ast::ExternalName>(target) != nullptr;
  });
}

}  // namespace

std::optional<cursiv::Range> RefalRenameProvider::prepareRename(
    const cursiv::Document& document, cursiv::Position position,
    const cursiv::CancellationToken& token) const {
  const auto found = services.references->findDeclarations(
      document, document.textDocument().offsetAt(position, token), token);
  if (external(found.targets)) return std::nullopt;
  return DefaultRenameProvider::prepareRename(document, position, token);
}

std::vector<RefalRenameProvider::RenameSite> RefalRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  if (external(targets)) return {};
  return DefaultRenameProvider::renameSites(targets, newName, token);
}

}  // namespace refal
