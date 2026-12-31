#include "protobuf/references/ProtobufScopeProvider.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <string_view>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "protobuf/references/Names.hpp"

namespace protobuf {

bool ProtobufScopeProvider::isRpc(const cursiv::ReferenceInfo& reference,
                                  std::string_view name) const {
  const cursiv::AstNode* node = reference.container;
  while (node != nullptr && !cursiv::ast_cast<ast::ServiceDef>(node))
    node = node->parent;
  return node != nullptr &&
         !reference.getDocument()->localSymbols.visitNamed(
             node, {name, true}, [](const auto&) { return false; });
}

bool ProtobufScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto* const document = reference.getDocument();
  if (document == nullptr) return true;
  const auto* const root = document->parseResult.valueAs<ast::Document>();
  if (root == nullptr) return true;
  const std::string scope = scopeOf(reference.container, packageOf(*root));

  std::shared_ptr<const ProtobufImports::Linked> imports;
  const auto visible = [&](const cursiv::AstNodeDescription& target) {
    if (target.documentId == document->id) return true;
    if (!imports) imports = _imports.linked(*document);
    return std::ranges::find(imports->documents, target.documentId) !=
           imports->documents.end();
  };
  const auto visit = [&](std::string_view name, const auto& take) {
    return DefaultScopeProvider::visitGlobalScope(
        reference, {name, true}, [&](const cursiv::AstNodeDescription& target) {
          return !visible(target) || take(target);
        });
  };

  // Completion: each type under the shortest name that reaches it from here.
  if (query.name.empty())
    return visit({}, [&](const cursiv::AstNodeDescription& target) {
      std::string_view around = scope;
      while (!around.empty() &&
             !(target.name.starts_with(around) &&
               target.name.substr(around.size()).starts_with('.'))) {
        const auto dot = around.rfind('.');
        around = around.substr(0, dot == std::string_view::npos ? 0 : dot);
      }
      cursiv::AstNodeDescription written = target;
      if (!around.empty()) written.name.remove_prefix(around.size() + 1);
      return isRpc(reference, written.name) || visitor(written);
    });

  // Whether the file or an import is in the package `name`, or below it.
  const auto isPackage = [&](std::string_view name) {
    const auto covers = [&](const cursiv::Document& file) {
      const auto* const tree = file.parseResult.valueAs<ast::Document>();
      if (tree == nullptr) return false;
      const std::string_view package = packageOf(*tree);
      return package.starts_with(name) &&
             (package.size() == name.size() || package[name.size()] == '.');
    };
    if (covers(*document)) return true;
    if (!imports) imports = _imports.linked(*document);
    return std::ranges::any_of(imports->documents, [&](cursiv::DocumentId id) {
      const auto file = shared.documents->getDocument(id);
      return file && covers(*file);
    });
  };

  // protoc finds an rpc of the service before any type outside it.
  if (isRpc(reference, query.name)) return true;

  const auto filter = reference.filter();
  const bool dotted = query.name.find('.') != std::string_view::npos;
  bool completed = true;
  resolveName(
      scope, query.name,
      [&](const std::string& name) {
        bool found = false;
        completed = visit(name, [&](const cursiv::AstNodeDescription& target) {
          found |= filter.accepts(target.type);
          return visitor(target);
        });
        return found || !completed;
      },
      // A package or a service holds the rest of a dotted name, as a type
      // does.
      [&](const std::string& name) {
        bool declared = false;
        (void)visit(name, [&](const cursiv::AstNodeDescription& target) {
          declared = dotted || !cursiv::ast_cast<ast::ServiceDef>(target.node);
          return !declared;
        });
        return declared || (dotted && isPackage(name));
      });
  return completed;
}

}  // namespace protobuf
