#include "oncrpc/references/OncrpcScopeProvider.hpp"

#include "oncrpc/ast.hpp"

namespace oncrpc {

bool OncrpcScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const type =
      cursiv::ast_cast<ast::NamedType>(reference.container);
  if (type == nullptr || type->prefix.empty()) return true;
  if (type->prefix == "struct")
    return cursiv::ast_cast<ast::StructDef>(target.node);
  if (type->prefix == "union")
    return cursiv::ast_cast<ast::UnionDef>(target.node);
  return cursiv::ast_cast<ast::EnumDef>(target.node);
}

}  // namespace oncrpc
