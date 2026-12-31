#include "guido/GuidoRenameProvider.hpp"

#include <algorithm>
#include <cctype>
#include <ranges>
#include <string>

#include "cursiv/syntax-tree/CstUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "guido/ast.hpp"

namespace guido {

std::vector<GuidoRenameProvider::RenameSite> GuidoRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  auto sites = DefaultRenameProvider::renameSites(targets, newName, token);
  const auto* const variable =
      cursiv::ast_cast<ast::VariableDecl>(targets.front());
  const auto* const score =
      variable ? cursiv::ast_cast<ast::Prog>(variable->parent) : nullptr;
  // A string is read again where its variable is used, and then `$name` means
  // the last declaration of the name.
  if (!score ||
      *std::ranges::find(score->variables | std::views::reverse, variable->name,
                         &ast::VariableDecl::name) != variable)
    return sites;
  for (const auto* other : score->variables) {
    const auto node = cursiv::findNodeForProperty(*other->value, "text");
    std::string text(node.text());
    bool changed = false;
    for (auto at = text.find(variable->name); at != text.npos;
         at = text.find(variable->name, at)) {
      const auto end = at + variable->name.size();
      if (end < text.size() &&
          (std::isalnum(static_cast<unsigned char>(text[end])) ||
           text[end] == '_')) {
        at = end;
        continue;
      }
      text.replace(at, variable->name.size(), newName);
      at += newName.size();
      changed = true;
    }
    if (changed)
      sites.push_back({variable->getDocument()->id,
                       {node.begin(), node.end()},
                       std::move(text)});
  }
  return sites;
}

}  // namespace guido
