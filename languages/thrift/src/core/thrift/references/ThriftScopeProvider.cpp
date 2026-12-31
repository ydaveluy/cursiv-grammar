#include "thrift/references/ThriftScopeProvider.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "thrift/ast.hpp"
#include "thrift/references/Includes.hpp"

namespace thrift {
namespace {

// What `type` stands for behind its typedefs: an enum, a struct or a container.
const cursiv::AstNode* trueType(const cursiv::AstNode* type) {
  // Typedefs that come back to one another have no type: the walk ends when it
  // meets the one it marked, at step 1, 2, 4, 8 and so on.
  const cursiv::AstNode* mark = nullptr;
  for (std::size_t step = 0;; ++step) {
    const auto* const named = cursiv::ast_cast<ast::NamedType>(type);
    if (named == nullptr) return type;
    const ast::TypeDefinition* const definition = named->definition.get();
    const auto* const alias = cursiv::ast_cast<ast::TypedefDef>(definition);
    if (alias == nullptr) return definition;
    if (alias == mark) return nullptr;
    if (std::has_single_bit(step)) mark = alias;
    type = alias->type;
  }
}

bool holds(const ast::ConstValue& slot, const cursiv::AstNode& value) {
  return std::visit(
      [&](const auto& held) {
        if constexpr (requires { held->parent; }) return held == &value;
        return false;
      },
      slot);
}

// The type that the constant `value` is written for, or null.
const cursiv::AstNode* expectedType(const cursiv::AstNode& value) {
  const cursiv::AstNode* const owner = value.parent;
  if (const auto* const field = cursiv::ast_cast<ast::Field>(owner))
    return trueType(field->type);
  if (const auto* const constant = cursiv::ast_cast<ast::ConstDef>(owner))
    return trueType(constant->type);
  if (cursiv::ast_cast<ast::ConstList>(owner) != nullptr) {
    const cursiv::AstNode* const type = expectedType(*owner);
    if (const auto* const list = cursiv::ast_cast<ast::ListType>(type))
      return trueType(list->element);
    const auto* const set = cursiv::ast_cast<ast::SetType>(type);
    return set != nullptr ? trueType(set->element) : nullptr;
  }
  const auto* const entry = cursiv::ast_cast<ast::ConstMapEntry>(owner);
  if (entry == nullptr) return nullptr;
  const cursiv::AstNode* const type = expectedType(*entry->parent);
  if (const auto* const map = cursiv::ast_cast<ast::MapType>(type))
    return trueType(holds(entry->key, value) ? map->key : map->value);
  const auto* const record = cursiv::ast_cast<ast::StructDef>(type);
  const auto* const key = std::get_if<std::string>(&entry->key);
  if (record == nullptr || key == nullptr) return nullptr;
  for (const ast::Field* const field : record->fields)
    if (field->name == *key) return trueType(field->type);
  return nullptr;
}

}  // namespace

const cursiv::AstNodeDescription* ThriftScopeProvider::getScopeEntry(
    const cursiv::ReferenceInfo& reference, std::string_view name) const {
  if (const auto* const entry =
          DefaultScopeProvider::getScopeEntry(reference, name))
    return entry;
  const auto* const use = cursiv::ast_cast<ast::ConstRef>(reference.container);
  const auto dot = name.rfind('.');
  if (use == nullptr || dot == name.npos) return nullptr;
  const auto* const owner = cursiv::ast_cast<ast::EnumDef>(expectedType(*use));
  if (owner == nullptr) return nullptr;
  // The index holds the value under the name of the file of its enum.
  const cursiv::Document& home = *owner->getDocument();
  std::string qualified(programName(cursiv::uriFileName(home.uri)));
  qualified.append(".")
      .append(owner->name)
      .append(".")
      .append(name.substr(dot + 1));
  const cursiv::AstNodeDescription* value = nullptr;
  (void)DefaultScopeProvider::visitGlobalScope(
      reference, cursiv::NameQuery{qualified, true},
      [&](const cursiv::AstNodeDescription& target) {
        if (target.documentId != home.id) return true;
        value = &target;
        return false;
      });
  return value;
}

bool ThriftScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  if (target.documentId != reference.getDocument()->id ||
      (cursiv::ast_cast<ast::ConstDef>(target.node) == nullptr &&
       cursiv::ast_cast<ast::ServiceDef>(target.node) == nullptr))
    return true;
  // A node made for completion takes the place of its parent.
  const cursiv::AstNode* use = reference.container;
  if (use->cstNodeId == cursiv::kNoNode) use = use->parent;
  return target.symbolId < use->cstNodeId;
}

bool ThriftScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  std::vector<cursiv::DocumentId> included;
  if (const auto* const document = reference.getDocument())
    for (const std::string& uri : includedFiles(*document, query.name))
      included.push_back(shared.documents->getDocumentId(uri));
  return DefaultScopeProvider::visitGlobalScope(
      reference, query, [&](const cursiv::AstNodeDescription& target) {
        return std::ranges::find(included, target.documentId) ==
                   included.end() ||
               visitor(target);
      });
}

}  // namespace thrift
