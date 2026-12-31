#include "cto/references/CtoScopeProvider.hpp"

#include <algorithm>

#include "cto/ast.hpp"
#include "cursiv/workspace/Document.hpp"

namespace cto {
namespace {

std::string_view namespaceOf(const cursiv::AstNodeDescription& target) {
  const auto* const model = cursiv::ast_cast<ast::Model>(target.node->parent);
  return model != nullptr ? model->namespaceName : std::string_view{};
}

bool isImportSite(const cursiv::ReferenceInfo& reference) {
  return cursiv::ast_cast<ast::Import>(reference.container) ||
         cursiv::ast_cast<ast::ImportedType>(reference.container);
}

}  // namespace

CtoScopeProvider::CtoScopeProvider(const cursiv::CoreServices& services)
    : DefaultScopeProvider(services), _imports(shared) {}

std::shared_ptr<const CtoScopeProvider::Imports> CtoScopeProvider::importsOf(
    const cursiv::Document& document) const {
  return _imports.get(document.id, [&]() -> std::shared_ptr<const Imports> {
    auto imports = std::make_shared<Imports>();
    if (const auto* const model = document.parseResult.valueAs<ast::Model>())
      for (const ast::Import* const import : model->imports) {
        if (import->wildcard) imports->wildcards.push_back(import->path);
        for (const ast::ImportedType* const type : import->types) {
          const std::string_view name = type->definition.refText;
          imports->names.insert_or_assign(type->alias.value_or(name),
                                          Source{import->path, name});
        }
        const std::string_view full = import->definition.refText;
        if (const auto dot = full.rfind('.'); dot != std::string_view::npos)
          imports->names.insert_or_assign(
              full.substr(dot + 1),
              Source{full.substr(0, dot), full.substr(dot + 1)});
      }
    return imports;
  });
}

std::optional<CtoScopeProvider::Source> CtoScopeProvider::sourceOf(
    const cursiv::ReferenceInfo& reference, std::string_view written) const {
  if (const auto* const type =
          cursiv::ast_cast<ast::ImportedType>(reference.container)) {
    const auto* const import = cursiv::ast_cast<ast::Import>(type->parent);
    return Source{import->path, written};
  }
  if (cursiv::ast_cast<ast::Import>(reference.container)) {
    const auto dot = written.rfind('.');
    return Source{written.substr(0, dot), written.substr(dot + 1)};
  }
  const auto imports = importsOf(*reference.getDocument());
  if (const auto at = imports->names.find(written); at != imports->names.end())
    return at->second;
  return std::nullopt;
}

bool CtoScopeProvider::hasNamespace(const cursiv::ReferenceInfo& reference,
                                    std::string_view space) const {
  return !space.empty() &&
         !DefaultScopeProvider::visitGlobalScope(
             reference, {space, true},
             [&](const cursiv::AstNodeDescription& target) {
               return target.documentId == reference.getDocument()->id ||
                      !cursiv::ast_cast<ast::Model>(target.node);
             });
}

bool CtoScopeProvider::mayBeOutside(
    const cursiv::ReferenceInfo& reference) const {
  const std::string_view written = reference.referenceText;
  // The types of the `concerto` namespace need no import.
  if (written == "Asset" || written == "Concept" || written == "Event" ||
      written == "Participant" || written == "Transaction")
    return true;
  if (const auto source = sourceOf(reference, written))
    return !hasNamespace(reference, source->space);
  return std::ranges::any_of(
      importsOf(*reference.getDocument())->wildcards,
      [&](std::string_view space) { return !hasNamespace(reference, space); });
}

bool CtoScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const document = reference.getDocument();
  if (target.documentId != document->id) return true;
  // An import names a type of another file.
  if (isImportSite(reference)) return false;
  // A name imported from another namespace comes before the file's own type.
  const std::string_view own = namespaceOf(target);
  const auto imports = importsOf(*document);
  if (const auto at = imports->names.find(target.name);
      at != imports->names.end())
    return at->second.space == own;
  return std::ranges::all_of(imports->wildcards, [&](std::string_view space) {
    return DefaultScopeProvider::visitGlobalScope(
        reference, {target.name, true},
        [&](const cursiv::AstNodeDescription& other) {
          return other.documentId == document->id ||
                 namespaceOf(other) != space;
        });
  });
}

bool CtoScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto* const document = reference.getDocument();
  if (document == nullptr) return true;
  const auto imports = importsOf(*document);
  // Visits the types named `name` in the namespaces that `wanted` accepts.
  const auto visit = [&](std::string_view name, const auto& wanted,
                         const auto& take) {
    return DefaultScopeProvider::visitGlobalScope(
        reference, {name, true}, [&](const cursiv::AstNodeDescription& target) {
          return target.documentId == document->id ||
                 !wanted(namespaceOf(target)) || take(target);
        });
  };
  const auto inWildcard = [&](std::string_view space) {
    return std::ranges::find(imports->wildcards, space) !=
           imports->wildcards.end();
  };

  // Completion: the types of an import, under the names this file gives them.
  if (query.name.empty()) {
    // The full name of `import namespace.Type` is not offered.
    if (cursiv::ast_cast<ast::Import>(reference.container)) return true;
    if (const auto* const type =
            cursiv::ast_cast<ast::ImportedType>(reference.container)) {
      const auto* const import = cursiv::ast_cast<ast::Import>(type->parent);
      return visit(
          {}, [&](std::string_view space) { return space == import->path; },
          visitor);
    }
    for (const auto& [written, source] : imports->names)
      if (!visit(
              source.name,
              [&](std::string_view space) { return space == source.space; },
              [&](cursiv::AstNodeDescription target) {
                target.name = written;
                return visitor(target);
              }))
        return false;
    return visit({}, inWildcard, visitor);
  }

  const auto source = sourceOf(reference, query.name);
  bool found = false;
  const bool completed = visit(
      source ? source->name : query.name,
      [&](std::string_view space) {
        return source ? space == source->space : inWildcard(space);
      },
      [&](const cursiv::AstNodeDescription& target) {
        found = true;
        return visitor(target);
      });
  // Looked up so that the file is linked again when a namespace comes.
  if (!found) (void)mayBeOutside(reference);
  return completed;
}

}  // namespace cto
