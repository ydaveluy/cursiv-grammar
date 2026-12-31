#include "pf/PfRenameProvider.hpp"

#include <string>

#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/CstNode.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pf/ast.hpp"

namespace pf {

std::vector<PfRenameProvider::RenameSite> PfRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  const auto* macro = cursiv::ast_cast<ast::Var>(targets.front());
  if (!macro)
    return DefaultRenameProvider::renameSites(targets, newName, token);
  if (newName.starts_with('$')) newName.remove_prefix(1);
  // The macros of that name, then the uses.
  const auto& document = *macro->getDocument();
  std::vector<const cursiv::AstNode*> same;
  for (const auto* node : document.parseResult.nodes())
    if (const auto* other = cursiv::ast_cast<ast::Var>(node);
        other && other->name == macro->name)
      same.push_back(other);
  auto sites = DefaultRenameProvider::renameSites(same, newName, token);
  const auto text = document.textDocument().getText();
  const auto& cst = document.parseResult.cst();
  const std::string use = "$" + std::string(newName);
  for (cursiv::NodeId id = 0; id < cst.size(); ++id) {
    const auto& record = cst[id];
    if (text.substr(record.begin, record.end - record.begin) == macro->name)
      sites.push_back({document.id, {record.begin, record.end}, use});
  }
  return sites;
}

}  // namespace pf
