#include "langium/references/LangiumImports.hpp"

#include <algorithm>
#include <filesystem>
#include <unordered_set>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "langium/ast.hpp"

namespace langium {

LangiumImports::LangiumImports(const cursiv::CoreServices& services)
    : DefaultCoreService(services) {
  _subscriptions = {
      shared.documentBuilder->onUpdate(
          [this](auto changed, auto deleted) { onUpdate(changed, deleted); }),
      shared.documentBuilder->onReset([this](const cursiv::Document& document,
                                             cursiv::DocumentState state) {
        if (state > cursiv::DocumentState::ComputedScopes) return;
        const std::scoped_lock lock(_mutex);
        _reaches.erase(document.id);
      })};
}

std::shared_ptr<const LangiumImports::Reach> LangiumImports::reach(
    const cursiv::Document& document) const {
  {
    const std::scoped_lock lock(_mutex);
    if (const auto at = _reaches.find(document.id); at != _reaches.end())
      return at->second;
  }
  auto reach = std::make_shared<Reach>();
  std::unordered_set<std::string> seen;
  std::vector<const cursiv::Document*> pending{&document};
  std::vector<std::shared_ptr<const cursiv::Document>> held;
  for (std::size_t next = 0; next < pending.size(); ++next) {
    const auto* const file = pending[next];
    const auto* const root = file->parseResult.valueAs<ast::Grammar>();
    if (root == nullptr) continue;
    const auto path = cursiv::fileUriToPath(file->uri);
    for (const auto* const import : root->imports) {
      if (import->path.empty()) continue;
      if (!path) {
        reach->complete = false;
        continue;
      }
      std::string target = import->path;
      if (!target.ends_with(".langium")) target += ".langium";
      const auto uri = cursiv::pathToFileUri(
          (std::filesystem::path(*path).parent_path() / target).string());
      if (!seen.insert(uri).second) continue;
      reach->uris.push_back(uri);
      if (auto source = shared.documents->getDocument(uri)) {
        reach->documents.push_back(source->id);
        pending.push_back(source.get());
        held.push_back(std::move(source));
      } else {
        reach->complete = false;
      }
    }
  }
  std::ranges::sort(reach->documents);
  const std::scoped_lock lock(_mutex);
  return _reaches.insert_or_assign(document.id, std::move(reach)).first->second;
}

void LangiumImports::onUpdate(std::span<const std::string_view> changed,
                              std::span<const std::string_view> deleted) {
  std::vector<cursiv::DocumentId> stale;
  {
    const std::scoped_lock lock(_mutex);
    std::unordered_set<std::string_view> updated(changed.begin(),
                                                 changed.end());
    updated.insert(deleted.begin(), deleted.end());
    std::erase_if(_reaches, [&](const auto& entry) {
      if (std::ranges::none_of(entry.second->uris, [&](const auto& uri) {
            return updated.contains(uri);
          }))
        return false;
      stale.push_back(entry.first);
      return true;
    });
  }
  for (const auto id : stale)
    if (const auto document = shared.documents->getDocument(id);
        document &&
        document->state.load() > cursiv::DocumentState::ComputedScopes)
      shared.documentBuilder->resetToState(
          *document, cursiv::DocumentState::ComputedScopes);
}

}  // namespace langium
