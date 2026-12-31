#include "bison/BisonRenameProvider.hpp"

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace bison {

std::vector<BisonRenameProvider::RenameSite> BisonRenameProvider::renameSites(
    std::span<const cursiv::AstNode* const> targets, std::string_view newName,
    const cursiv::CancellationToken& token) const {
  auto sites = DefaultRenameProvider::renameSites(targets, newName, token);
  std::erase_if(sites, [&](const RenameSite& site) {
    const auto document = shared.documents->getDocument(site.document);
    return document &&
           document->textDocument().getText()[site.span.begin] == '"';
  });
  return sites;
}

}  // namespace bison
