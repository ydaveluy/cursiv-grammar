#include "flatbuffers/references/FlatbuffersScopeProvider.hpp"

#include <string>
#include <string_view>

#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/workspace/Document.hpp"
#include "flatbuffers/ast.hpp"
#include "flatbuffers/references/Namespaces.hpp"

namespace flatbuffers {

bool FlatbuffersScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto* const document = reference.getDocument();
  if (document == nullptr) return true;
  const auto* const schema = document->parseResult.valueAs<ast::Schema>();
  if (schema == nullptr) return true;
  // A node made for completion takes the place of its parent.
  const cursiv::AstNode* use = reference.container;
  if (use->cstNodeId == cursiv::kNoNode) use = use->parent;
  std::string_view space = namespaceOf(*schema, *use);
  const auto included = _includes.of(*document);
  const auto visit = [&](std::string_view name, const auto& take) {
    return DefaultScopeProvider::visitGlobalScope(
        reference, {name, true}, [&](const cursiv::AstNodeDescription& target) {
          return (target.documentId != document->id &&
                  !included->documents.contains(target.documentId)) ||
                 take(target);
        });
  };

  const cursiv::Cst& cst = document->parseResult.cst();
  // Whether `target` is declared in this file, after the reference.
  const auto later = [&](const cursiv::AstNodeDescription& target) {
    return target.documentId == document->id &&
           cst.subtreeBegin(target.symbolId) > use->cstNodeId;
  };

  // Completion: each type under the shortest name that reaches it from here.
  // Below this place, only a table can be named, by its short or full name.
  if (query.name.empty())
    return visit({}, [&](const cursiv::AstNodeDescription& target) {
      const bool below = later(target);
      if (below && cursiv::ast_cast<ast::TypeDecl>(target.node) == nullptr)
        return true;
      std::string_view around = space;
      while (!around.empty() &&
             !(target.name.starts_with(around) &&
               target.name.substr(around.size()).starts_with('.')))
        around = outerOf(around);
      cursiv::AstNodeDescription written = target;
      if (!around.empty()) written.name.remove_prefix(around.size() + 1);
      if (below && written.name.find('.') != std::string_view::npos)
        written.name = target.name;
      return visitor(written);
    });

  const auto filter = reference.filter();
  bool found = false;
  bool completed = true;
  // Looks in one namespace, among the tables or else the enums and unions.
  const auto search = [&](std::string_view around, bool tables) {
    std::string name(around);
    if (!name.empty()) name += '.';
    name += query.name;
    completed = visit(name, [&](const cursiv::AstNodeDescription& target) {
      if (later(target) ||
          (cursiv::ast_cast<ast::TypeDecl>(target.node) != nullptr) != tables)
        return true;
      found |= filter.accepts(target.type);
      return visitor(target);
    });
    return found || !completed;
  };
  // The order of flatc: `root_type` is read as written, then in its namespace;
  // other names are an enum or a union before they are a table.
  if (cursiv::ast_cast<ast::Root>(reference.container)) {
    if (search({}, true) || search(space, true)) return completed;
  } else {
    for (const bool tables : {false, true})
      for (std::string_view around = space;; around = outerOf(around)) {
        if (search(around, tables)) return completed;
        if (around.empty()) break;
      }
  }

  // A table used before its declaration may be written in another namespace.
  const auto named =
      included->tables.find(query.name.substr(query.name.rfind('.') + 1));
  if (named == included->tables.end()) return true;
  for (ast::Decl* const decl : named->second) {
    if (cst.subtreeBegin(decl->cstNodeId) <= use->cstNodeId) continue;
    std::string name(namespaceOf(*schema, *decl));
    if (!name.empty()) name += '.';
    name += named->first;
    if (query.name == named->first || query.name == name)
      // The linker keeps the address: hand over the entry of the index.
      return visit(name, [&](const cursiv::AstNodeDescription& target) {
        return target.node != decl || visitor(target);
      });
  }
  return true;
}

}  // namespace flatbuffers
