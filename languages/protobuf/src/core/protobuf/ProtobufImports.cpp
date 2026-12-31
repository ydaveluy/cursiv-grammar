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
  if (state > cursiv::DocumentState::ComputedScopes) return;
  const std::scoped_lock lock(_mutex);
  _linked.erase(document.id);
}

void ProtobufImports::onUpdate(std::span<const std::string_view> changed,
                               std::span<const std::string_view> deleted) {
  if (changed.empty() && deleted.empty()) return;
  std::vector<cursiv::DocumentId> stale;
  {
    const std::scoped_lock lock(_mutex);
    if (_linked.empty()) return;
    std::unordered_set<std::string_view> updates(changed.begin(),
                                                 changed.end());
    updates.insert(deleted.begin(), deleted.end());
    std::erase_if(_linked, [&](const auto& entry) {
      if (std::ranges::none_of(entry.second->tried, [&](const auto& uri) {
            return updates.contains(uri);
          }))
        return false;
      stale.push_back(entry.first);
      return true;
    });
  }
  for (const auto id : stale)
    if (auto d = shared.documents->getDocument(id);
        d && d->state.load() > cursiv::DocumentState::ComputedScopes)
      shared.documentBuilder->resetToState(
          *d, cursiv::DocumentState::ComputedScopes);
}

bool ProtobufImports::visit(
    const cursiv::Document& document, const ast::Document& node,
    cursiv::FunctionRef<Source(const std::string&)> find,
    cursiv::FunctionRef<const ast::Document*(Source, bool ambiguous)> use,
    const cursiv::CancellationToken& token) const {
  if (node.imports.empty()) return true;
  std::vector<std::filesystem::path> roots;
  if (const auto path = cursiv::fileUriToPath(document.uri))
    for (auto folder = std::filesystem::path(*path);
         folder != folder.parent_path();)
      roots.push_back(folder = folder.parent_path());
  for (const auto& folder : shared.workspaceManager->workspaceFolders())
    if (const auto path = cursiv::fileUriToPath(folder.uri))
      roots.emplace_back(*path);

  bool complete = true;
  std::unordered_set<std::string_view> visited;
  std::vector<const ast::Import*> pending(node.imports.begin(),
                                          node.imports.end());
  for (std::size_t next = 0; next < pending.size(); ++next) {
    cursiv::throwIfCancelled(token);
    const std::string_view path = pending[next]->path;
    if (!visited.insert(path).second) continue;
    const std::span<const std::filesystem::path> folders =
        validImportPath(path) ? std::span(roots) : std::span(roots).first(0);
    Source nearest;
    std::string chosen;
    bool self = false, ambiguous = false;
    for (const auto& root : folders) {
      auto uri =
          cursiv::pathToFileUri((root / std::filesystem::path(path)).string());
      self |= uri == document.uri;
      // A workspace folder is often also a folder above the file.
      if (uri == document.uri || uri == chosen) continue;
      auto source = find(uri);
      if (!source) continue;
      ambiguous = nearest != nullptr;
      if (ambiguous) break;
      nearest = std::move(source);
      chosen = std::move(uri);
    }
    complete &= !ambiguous && (nearest != nullptr || self);
    if (!nearest) continue;
    if (const auto* target = use(std::move(nearest), ambiguous))
      for (const auto* dependency : target->imports)
        if (dependency->isPublic) pending.push_back(dependency);
  }
  return complete;
}

std::vector<std::shared_ptr<const cursiv::Document>> ProtobufImports::load(
    const cursiv::Document& document, const ast::Document& node,
    const cursiv::CancellationToken& token) const {
  std::vector<Source> imported;
  visit(
      document, node,
      [&](const std::string& uri) -> Source {
        if (auto source = shared.documents->getDocument(uri)) return source;
        std::string text;
        try {
          text = shared.fileSystemProvider->readFile(uri);
        } catch (const cursiv::FileSystemError&) {
          return nullptr;
        }
        return shared.documentFactory->fromTextDocument(
            cursiv::TextDocument::create(
                uri, services.languageMetaData.languageId, 0, std::move(text)),
            token);
      },
      [&](Source source, bool ambiguous) -> const ast::Document* {
        const auto* target = source->parseResult.valueAs<ast::Document>();
        if (ambiguous || !target || !source->parseResult.accepted ||
            source->parseRecovered())
          return nullptr;
        imported.push_back(std::move(source));
        return target;
      },
      token);
  return imported;
}

std::shared_ptr<const ProtobufImports::Linked> ProtobufImports::linked(
    const cursiv::Document& document) const {
  {
    const std::scoped_lock lock(_mutex);
    if (const auto at = _linked.find(document.id); at != _linked.end())
      return at->second;
  }
  auto result = std::make_shared<Linked>();
  if (const auto* const node = document.parseResult.valueAs<ast::Document>())
    result->complete = visit(
        document, *node,
        [&](const std::string& uri) -> Source {
          result->tried.push_back(uri);
          return shared.documents->getDocument(uri);
        },
        [&](Source source, bool) {
          result->documents.push_back(source->id);
          return source->parseResult.valueAs<ast::Document>();
        },
        cursiv::kNoCancel);
  const std::scoped_lock lock(_mutex);
  return _linked.insert_or_assign(document.id, std::move(result)).first->second;
}

}  // namespace protobuf
