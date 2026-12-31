#include "langium/references/LangiumScopeProvider.hpp"

#include <algorithm>
#include <memory>

#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "langium/ast.hpp"

namespace langium {

bool LangiumScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  // Only a reference to a type may name an inferred type.
  if (!reference.filter().accepts(&cursiv::kAstTypeTag<ast::InferredType>))
    return true;
  const auto* const rule =
      cursiv::ast_cast<ast::AbstractParserRule>(target.node);
  return rule == nullptr ||
         (rule->returnType.refText.empty() && rule->dataType.empty() &&
          rule->inferredType == nullptr);
}

bool LangiumScopeProvider::visitGlobalScope(
    const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
    cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
    const {
  const auto* const document = reference.getDocument();
  if (document == nullptr) return true;
  std::shared_ptr<const LangiumImports::Reach> reach;
  return DefaultScopeProvider::visitGlobalScope(
      reference, query, [&](const cursiv::AstNodeDescription& target) {
        if (!reach) reach = _imports.reach(*document);
        return !std::ranges::binary_search(reach->documents,
                                           target.documentId) ||
               visitor(target);
      });
}

}  // namespace langium
