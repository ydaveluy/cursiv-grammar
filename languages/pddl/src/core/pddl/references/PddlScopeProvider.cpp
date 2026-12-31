#include "pddl/references/PddlScopeProvider.hpp"

#include <algorithm>
#include <string_view>
#include <utility>
#include <variant>

#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/NameQuery.hpp"
#include "pddl/ast.hpp"

namespace pddl {
namespace {

// Whether `name` is listed under `:types`.
bool declaresType(const ast::Name& name) {
  const cursiv::AstNode* list = name.parent;
  if (cursiv::ast_cast<ast::TypedGroup>(list)) list = list->parent;
  const auto* const domain = cursiv::ast_cast<ast::Domain>(list->parent);
  return domain && domain->types == list;
}

}  // namespace

// A type is wanted after `-`, and nowhere else.
bool PddlScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const name = cursiv::ast_cast<ast::Name>(target.node);
  return !name || declaresType(*name) ==
                      static_cast<bool>(
                          cursiv::ast_cast<ast::Type>(reference.container));
}

bool PddlScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  // `(:domain ...)` names a domain of the problem's folder, else of any file:
  // the one whose URI begins most like that of the problem.
  if (cursiv::ast_cast<ast::Problem>(reference.container)) {
    if (query.name.empty())
      return DefaultScopeProvider::visitGlobalScope(reference, query, visitor);
    const std::string_view uri = reference.getDocument()->uri;
    const auto folderOf = [](std::string_view path) {
      return path.substr(0, path.rfind('/'));
    };
    const auto closeness = [&](const cursiv::AstNodeDescription& entry) {
      const std::string_view other = entry.node->getDocument()->uri;
      return std::pair{folderOf(other) == folderOf(uri),
                       std::ranges::mismatch(uri, other).in1 - uri.begin()};
    };
    const cursiv::AstNodeDescription* best = nullptr;
    (void)DefaultScopeProvider::visitGlobalScope(
        reference, query, [&](const cursiv::AstNodeDescription& entry) {
          if (cursiv::ast_cast<ast::Domain>(entry.node) &&
              (!best || closeness(entry) > closeness(*best)))
            best = &entry;
          return true;
        });
    return !best || visitor(*best);
  }
  const auto* const document = reference.getDocument();
  const auto* const root =
      document ? document->parseResult.valueAs<ast::Document>() : nullptr;
  if (!root) return true;
  const auto* const problem = std::get_if<ast::Problem*>(&root->content);
  const ast::Domain* const domain =
      problem ? (*problem)->domainName.get() : nullptr;
  if (!domain) return true;
  const auto& symbols = domain->getDocument()->localSymbols;
  if (!query.name.empty()) return symbols.visitNamed(domain, query, visitor);
  return std::ranges::all_of(symbols.forContainer(domain), visitor);
}

}  // namespace pddl
