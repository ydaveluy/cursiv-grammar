#include "pegen/references/PegenScopeProvider.hpp"

#include <algorithm>
#include <string_view>

#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "pegen/ast.hpp"

namespace pegen {

std::vector<std::string> includedFiles(const cursiv::Document& document) {
  std::vector<std::string> files;
  const auto* const grammar = document.parseResult.valueAs<ast::Grammar>();
  if (grammar == nullptr) return files;
  const std::string folder =
      cursiv::fileUriToPath(document.uri.substr(0, document.uri.rfind('/') + 1))
          .value_or("/");
  for (const ast::Meta* const meta : grammar->metas) {
    const std::string_view path = meta->valueString;
    if (meta->name == "include" && path.size() > 2)
      files.push_back(cursiv::pathToFileUri(
          folder + std::string(path.substr(1, path.size() - 2))));
  }
  return files;
}

bool PegenScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto& from = *reference.getDocument();
  const auto& to = *target.node->getDocument();
  const auto includes = [](const cursiv::Document& file,
                           const cursiv::Document& other) {
    const auto files = includedFiles(file);
    return std::ranges::find(files, other.uri) != files.end();
  };
  return &from == &to || includes(from, to) || includes(to, from);
}

}  // namespace pegen
