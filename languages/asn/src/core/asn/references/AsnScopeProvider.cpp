#include "asn/references/AsnScopeProvider.hpp"

#include <string>
#include <unordered_set>

#include "asn/ast.hpp"
#include "cursiv/syntax-tree/AstWalk.hpp"
#include "cursiv/workspace/Document.hpp"

namespace asn {
namespace {

bool isLowercase(std::string_view name) {
  return !name.empty() && name.front() >= 'a' && name.front() <= 'z';
}

std::string joined(std::string_view module, std::string_view name) {
  return std::string(module).append(".").append(name);
}

}  // namespace

std::string_view writtenModule(const cursiv::ReferenceInfo& reference) {
  const cursiv::AstNode* const site = reference.container;
  if (const auto* const symbol = cursiv::ast_cast<ast::Symbol>(site))
    if (const auto* const list =
            cursiv::ast_cast<ast::ImportsFromModule>(symbol->parent))
      return list->moduleName;
  if (const auto* const type = cursiv::ast_cast<ast::ReferencedType>(site))
    return type->moduleRef;
  if (const auto* const type =
          cursiv::ast_cast<ast::DefinedObjectClassRef>(site))
    return type->moduleRef;
  return {};
}

std::string_view importedFrom(const cursiv::AstNode& node,
                              std::string_view name) {
  std::string_view from;
  const auto* const module = cursiv::containerOfType<ast::Module>(&node);
  if (module == nullptr) return from;
  (void)module->getDocument()->localSymbols.visitNamed(
      module, {name, true}, [&](const cursiv::AstNodeDescription& entry) {
        if (cursiv::ast_cast<ast::Symbol>(entry.node))
          from = cursiv::ast_cast<ast::ImportsFromModule>(entry.node->parent)
                     ->moduleName;
        return from.empty();
      });
  return from;
}

std::string_view sourceModule(const cursiv::ReferenceInfo& reference,
                              std::string_view name) {
  const std::string_view written = writtenModule(reference);
  return written.empty() ? importedFrom(*reference.container, name) : written;
}

bool AsnScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  // A reference that names another module sees no name of its own.
  if (const std::string_view written = writtenModule(reference);
      !written.empty()) {
    const auto* const own =
        cursiv::containerOfType<ast::Module>(reference.container);
    if (own && own->name != written &&
        cursiv::containerOfType<ast::Module>(target.node) == own)
      return false;
  }
  // A lowercase name is a value: only `IMPORTS` and `EXPORTS` offer it.
  return !cursiv::ast_cast<ast::ValueAssignment>(target.node) ||
         !isLowercase(target.name) || isLowercase(reference.referenceText) ||
         cursiv::ast_cast<ast::Symbol>(reference.container);
}

bool AsnScopeProvider::visitImported(
    const cursiv::ReferenceInfo& reference, std::string_view from,
    std::string_view name,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  std::unordered_set<std::string_view> seen;
  while (!from.empty() && seen.insert(from).second) {
    // A module may hand on a name that it imports itself.
    std::string_view next;
    if (!DefaultScopeProvider::visitGlobalScope(
            reference, {joined(from, name), true},
            [&](const cursiv::AstNodeDescription& target) {
              const auto* const symbol =
                  cursiv::ast_cast<ast::Symbol>(target.node);
              if (symbol == nullptr) return visitor(target);
              next = cursiv::ast_cast<ast::ImportsFromModule>(symbol->parent)
                         ->moduleName;
              return true;
            }))
      return false;
    from = next;
  }
  return true;
}

bool AsnScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  if (!query.name.empty())
    return visitImported(reference, sourceModule(reference, query.name),
                         query.name, visitor);
  // Completion: all of the module asked for, or else the imported names.
  const std::string_view from = writtenModule(reference);
  if (!from.empty())
    return DefaultScopeProvider::visitGlobalScope(
        reference, query, [&](const cursiv::AstNodeDescription& target) {
          const auto dot = target.name.find('.');
          if (dot == target.name.npos || target.name.substr(0, dot) != from)
            return true;
          cursiv::AstNodeDescription local = target;
          local.name.remove_prefix(dot + 1);
          return visitor(local);
        });
  if (const auto* const module =
          cursiv::containerOfType<ast::Module>(reference.container))
    for (const ast::ImportsFromModule* const list : module->imports)
      for (const ast::Symbol* const symbol : list->symbols) {
        const std::string_view name = symbol->name.refText;
        if (!visitImported(reference, list->moduleName, name,
                           [&](const cursiv::AstNodeDescription& target) {
                             cursiv::AstNodeDescription local = target;
                             local.name = name;
                             return visitor(local);
                           }))
          return false;
      }
  return true;
}

}  // namespace asn
