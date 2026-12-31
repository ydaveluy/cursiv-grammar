#include "thrift/references/Includes.hpp"

#include "cursiv/utils/UriUtils.hpp"
#include "thrift/ast.hpp"

namespace thrift {

std::string_view programName(std::string_view path) {
  path.remove_prefix(path.rfind('/') + 1);
  return path.substr(0, path.rfind('.'));
}

std::vector<std::string> includedFiles(const cursiv::Document& document,
                                       std::string_view name) {
  std::vector<std::string> files;
  const auto* const root = document.parseResult.valueAs<ast::Document>();
  if (root == nullptr) return files;
  const std::string folder =
      cursiv::fileUriToPath(document.uri.substr(0, document.uri.rfind('/') + 1))
          .value_or("/");
  for (const ast::Header* const header : root->headers) {
    const auto* const include = cursiv::ast_cast<ast::Include>(header);
    if (include == nullptr) continue;
    const std::string_view program = programName(include->path);
    if (!name.empty() && !(name.starts_with(program) &&
                           name.substr(program.size()).starts_with('.')))
      continue;
    files.push_back(cursiv::pathToFileUri(include->path.starts_with('/')
                                              ? include->path
                                              : folder + include->path));
  }
  return files;
}

}  // namespace thrift
