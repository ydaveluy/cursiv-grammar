#include "flatbuffers/references/FlatbuffersIncludes.hpp"

#include <algorithm>
#include <filesystem>
#include <vector>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "flatbuffers/ast.hpp"

namespace flatbuffers {

FlatbuffersIncludes::FlatbuffersIncludes(const cursiv::CoreServices& services)
    : DefaultCoreService(services),
      _subscriptions{
          shared.documentBuilder->onUpdate([this](auto changed, auto deleted) {
            onUpdate(changed, deleted);
          }),
          shared.documentBuilder->onReset(
              [this](const cursiv::Document& document,
                     cursiv::DocumentState state) {
                if (state > cursiv::DocumentState::ComputedScopes) return;
                const std::scoped_lock lock(_mutex);
                _closures.erase(document.id);
              })} {}

std::shared_ptr<const FlatbuffersIncludes::Closure> FlatbuffersIncludes::of(
    const cursiv::Document& document) const {
  {
    const std::scoped_lock lock(_mutex);
    if (const auto at = _closures.find(document.id); at != _closures.end())
      return at->second;
  }
  auto closure = std::make_shared<Closure>();
  std::vector<std::shared_ptr<const cursiv::Document>> files;
  const auto follow = [&](const cursiv::Document& file) {
    const auto* const schema = file.parseResult.valueAs<ast::Schema>();
    if (schema == nullptr) return;
    // A path is relative to the folder of the file that includes it.
    const std::filesystem::path folder =
        cursiv::fileUriToPath(file.uri.substr(0, file.uri.rfind('/') + 1))
            .value_or("/");
    for (const ast::Include* const include : schema->includes) {
      if (include->isNative) continue;
      const auto [uri, added] = closure->uris.insert(
          cursiv::pathToFileUri((folder / include->path).string()));
      if (!added) continue;
      if (auto next = shared.documents->getDocument(*uri)) {
        closure->documents.insert(next->id);
        files.push_back(std::move(next));
      } else {
        closure->complete = false;
      }
    }
  };
  if (const auto* const schema = document.parseResult.valueAs<ast::Schema>())
    for (ast::Decl* const decl : schema->declarations)
      if (const auto* const table = cursiv::ast_cast<ast::TypeDecl>(decl))
        closure->tables[table->name].push_back(decl);
  follow(document);
  for (std::size_t next = 0; next < files.size(); ++next) follow(*files[next]);
  const std::scoped_lock lock(_mutex);
  return _closures.insert_or_assign(document.id, std::move(closure))
      .first->second;
}

void FlatbuffersIncludes::onUpdate(std::span<const std::string_view> changed,
                                   std::span<const std::string_view> deleted) {
  std::vector<cursiv::DocumentId> stale;
  {
    const std::scoped_lock lock(_mutex);
    std::erase_if(_closures, [&](const auto& entry) {
      const auto looked = [&](std::string_view uri) {
        return entry.second->uris.contains(std::string(uri));
      };
      if (std::ranges::none_of(changed, looked) &&
          std::ranges::none_of(deleted, looked))
        return false;
      stale.push_back(entry.first);
      return true;
    });
  }
  // A file that now includes another one changes what its includers see.
  for (const auto id : stale)
    if (const auto document = shared.documents->getDocument(id);
        document &&
        document->state.load() > cursiv::DocumentState::ComputedScopes)
      shared.documentBuilder->resetToState(
          *document, cursiv::DocumentState::ComputedScopes);
}

}  // namespace flatbuffers
