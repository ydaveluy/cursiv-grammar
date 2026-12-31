#include "lark/references/LarkReferences.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "lark/ast.hpp"

namespace lark {

std::vector<const cursiv::AstNode*> LarkReferences::getSelfNodes(
    const cursiv::AstNode& node, const cursiv::CancellationToken& token) const {
  // A template parameter stands alone.
  const auto parameter = [](const cursiv::AstNode& other) {
    return cursiv::ast_cast<ast::Declaration>(other.parent) != nullptr;
  };
  const auto name = services.nameProvider->getName(node);
  if (!name || parameter(node)) return {};
  std::vector<const cursiv::AstNode*> declarations;
  for (const auto* const other : node.getDocument()->parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    if (services.nameProvider->getName(*other) == name && !parameter(*other))
      declarations.push_back(other);
  }
  return declarations;
}

}  // namespace lark
