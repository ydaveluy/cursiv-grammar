#include "protobuf/ProtobufImports.hpp"

#include <algorithm>
#include <filesystem>
#include <ranges>
#include <stdexcept>
#include <unordered_set>
#include <utility>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/FileSystemProvider.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"

namespace protobuf {
namespace {

bool validImportPath(std::string_view path) {
  if (path.empty() || path.find('\\') != std::string_view::npos ||
      path.find('\0') != std::string_view::npos ||
      std::filesystem::path(path).has_root_path())
    return false;
  for (const auto part : path | std::views::split('/')) {
    const std::string_view segment(part.begin(), part.end());
    if (segment.empty() || segment == "." || segment == "..") return false;
  }
  return true;
}

}  // namespace

ProtobufImports::ProtobufImports(const cursiv::CoreServices& services)
    : DefaultCoreService(services) {
  if (!shared.documentBuilder)
    throw std::logic_error("Protobuf imports require a document builder");
  _subscriptions = {
      shared.documentBuilder->onUpdate(
          [this](auto changed, auto deleted) { onUpdate(changed, deleted); }),
      shared.documentBuilder->onReset(
          [this](const cursiv::Document& document,
                 cursiv::DocumentState state) { onReset(document, state); })};
}

void ProtobufImports::onReset(const cursiv::Document& document,
                              cursiv::DocumentState state) {
  if (state != cursiv::DocumentState::Changed) return;
  const std::scoped_lock lock(_mutex);
  _candidates.erase(document.id);
}

void ProtobufImports::onUpdate(std::span<const std::string_view> changed,
                               std::span<const std::string_view> deleted) {
  if (changed.empty() && deleted.empty()) return;
  std::vector<cursiv::DocumentId> affected;
  {
    const std::scoped_lock lock(_mutex);
    if (_candidates.empty()) return;
    std::unordered_set<std::string_view> updates(changed.begin(),
                                                 changed.end());
    updates.insert(deleted.begin(), deleted.end());
    for (const auto& [id, imports] : _candidates)
      if (std::ranges::any_of(
              imports, [&](const auto& uri) { return updates.contains(uri); }))
        affected.push_back(id);
  }
  for (const auto id : affected)
    if (auto d = shared.documents->getDocument(id);
        d && d->state.load() == cursiv::DocumentState::Validated)
      shared.documentBuilder->resetToState(
          *d, cursiv::DocumentState::IndexedReferences);
}

std::vector<std::shared_ptr<const cursiv::Document>> ProtobufImports::load(
    const cursiv::Document& document, const ast::Document& node,
    const cursiv::CancellationToken& token) const {
  if (node.imports.empty()) return {};
  std::vector<std::shared_ptr<const cursiv::Document>> imported;
  std::vector<std::filesystem::path> roots;
  for (const auto& folder : shared.workspaceManager->workspaceFolders())
    if (const auto path = cursiv::fileUriToPath(folder.uri))
      roots.emplace_back(*path);
  if (roots.empty())
    if (const auto path = cursiv::fileUriToPath(document.uri))
      roots.push_back(std::filesystem::path(*path).parent_path());

  std::unordered_set<std::string_view> visited;
  std::vector<std::string> candidates;
  std::vector<const ast::Import*> pending(node.imports.begin(),
                                          node.imports.end());
  for (std::size_t next = 0; next < pending.size(); ++next) {
    cursiv::throwIfCancelled(token);
    const std::string_view path = pending[next]->path;
    if (!visited.insert(path).second || !validImportPath(path)) continue;
    for (const auto& root : roots) {
      const auto uri =
          cursiv::pathToFileUri((root / std::filesystem::path(path)).string());
      if (uri == document.uri) break;
      candidates.push_back(uri);
      auto source = shared.documents->getDocument(uri);
      if (!source) {
        std::string text;
        try {
          text = shared.fileSystemProvider->readFile(uri);
        } catch (const cursiv::FileSystemError&) {
          continue;
        }
        source = shared.documentFactory->fromTextDocument(
            cursiv::TextDocument::create(
                uri, services.languageMetaData.languageId, 0, std::move(text)),
            token);
      }
      const auto* target = source->parseResult.valueAs<ast::Document>();
      if (target && source->parseResult.accepted && !source->parseRecovered()) {
        for (const auto* dependency : target->imports)
          if (dependency->isPublic) pending.push_back(dependency);
        imported.push_back(std::move(source));
      }
      break;
    }
  }
  // A file that appears in an earlier root can replace the current match.
  if (document.id != cursiv::kNoDocument) {
    const std::scoped_lock lock(_mutex);
    if (candidates.empty())
      _candidates.erase(document.id);
    else
      _candidates.insert_or_assign(document.id, std::move(candidates));
  }
  return imported;
}

}  // namespace protobuf
