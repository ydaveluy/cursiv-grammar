#include "yara/references/YaraScopeProvider.hpp"

#include <algorithm>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/NameQuery.hpp"
#include "yara/ast.hpp"

namespace yara {
namespace {

// Whether `node` is what a `.`, a call or an index applies to.
bool isObject(const cursiv::AstNode* node) {
  if (const auto* m = cursiv::ast_cast<ast::MemberExpr>(node->parent))
    return m->object == node;
  if (const auto* c = cursiv::ast_cast<ast::CallExpr>(node->parent))
    return c->callee == node;
  const auto* const i = cursiv::ast_cast<ast::IndexExpr>(node->parent);
  return i && i->base == node;
}

std::vector<cursiv::DocumentId> includedBy(const cursiv::Document& document,
                                           const cursiv::Documents& documents) {
  std::vector<cursiv::DocumentId> files;
  const auto* const root = document.parseResult.valueAs<ast::Document>();
  if (!root) return files;
  const std::string folder =
      cursiv::fileUriToPath(document.uri.substr(0, document.uri.rfind('/') + 1))
          .value_or("/");
  for (const auto& declaration : root->declarations) {
    const auto* const include = std::get_if<ast::IncludeDecl*>(&declaration);
    if (!include) continue;
    // Absolute as YARA reads it: `/x`, or `C:/x` with a drive.
    const std::string_view path = (*include)->path;
    const bool absolute =
        path.starts_with('/') || (path.size() > 1 && path[1] == ':');
    files.push_back(documents.getDocumentId(cursiv::pathToFileUri(
        absolute ? std::string(path) : folder + std::string(path))));
  }
  return files;
}

}  // namespace

bool YaraScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  if (!cursiv::ast_cast<ast::RuleDecl>(target.node)) return true;
  if (isObject(reference.container)) return false;
  const auto& document = *reference.getDocument();
  if (target.documentId != document.id) return true;
  // A node made for completion has no place of its own.
  const cursiv::AstNode* use = reference.container;
  while (use->cstNodeId == cursiv::kNoNode && use->parent) use = use->parent;
  return document.parseResult.cst().subtreeBegin(target.symbolId) <=
         use->cstNodeId;
}

bool YaraScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto& document = *reference.getDocument();
  const auto* const root = document.parseResult.valueAs<ast::Document>();
  // A rule that the file declares further down is not one of another file.
  const auto declaredHere = [&](std::string_view name) {
    return !document.localSymbols.visitNamed(root, {name, true},
                                             [](const auto&) { return false; });
  };
  if (!query.name.empty() && declaredHere(query.name)) return true;
  const auto included = _includes.get(
      document.id, [&] { return includedBy(document, *shared.documents); });
  for (const bool wanted : {true, false})
    if (!DefaultScopeProvider::visitGlobalScope(
            reference, query, [&](const cursiv::AstNodeDescription& target) {
              return (std::ranges::find(included, target.documentId) !=
                      included.end()) != wanted ||
                     (query.name.empty() && declaredHere(target.name)) ||
                     visitor(target);
            }))
      return false;
  return true;
}

}  // namespace yara
