#include "mps/MpsRenameProvider.hpp"

#include <algorithm>
#include <string>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/CstUtils.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "mps/MpsGrammar.hpp"
#include "mps/ast.hpp"

namespace mps {

std::vector<MpsRenameProvider::RenameSite> MpsRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  // A name typed over a fixed field comes with the blanks of that field.
  const auto name = fieldText<0>(newName);
  auto sites = DefaultRenameProvider::renameSites(targets, name, token);
  // The RHS and RANGES cards name rows too, after a set name that may be left
  // out: a row, a value, a row, a value. They mean the first row of the name.
  const auto* const row = cursiv::ast_cast<ast::RowDecl>(targets.front());
  const auto* const model =
      row ? cursiv::ast_cast<ast::Model>(row->parent) : nullptr;
  if (model &&
      *std::ranges::find(model->rows, row->name, &ast::RowDecl::name) == row)
    for (const auto* cards : {&model->rhs, &model->ranges})
      for (const auto* card : *cards) {
        cursiv::throwIfCancelled(token);
        const auto fields = cursiv::findNodesForProperty(
            *card, "fields", row->getDocument(), token);
        for (auto i = card->fields.size() % 2; i < card->fields.size(); i += 2)
          if (card->fields[i] == row->name)
            sites.push_back({row->getDocument()->id,
                             {fields[i].begin(), fields[i].end()},
                             std::string(name)});
      }
  for (auto& site : sites) {
    const auto document = shared.documents->getDocument(site.document);
    if (!document) continue;
    const auto old = document->textDocument().getText().substr(
        site.span.begin, site.span.end - site.span.begin);
    const auto lead = old.find_first_not_of(" \t");
    if (lead == 0 && old.find_last_not_of(" \t") + 1 == old.size()) continue;
    site.text.insert(0, old.substr(0, lead));
    if (site.text.size() < old.size()) site.text.resize(old.size(), ' ');
  }
  return sites;
}

}  // namespace mps
