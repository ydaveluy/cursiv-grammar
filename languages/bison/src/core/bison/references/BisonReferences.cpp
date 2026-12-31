#include "bison/references/BisonReferences.hpp"

#include "cursiv/references/NameProvider.hpp"
#include "cursiv/services/CoreServices.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"

namespace bison {

std::vector<const cursiv::AstNode*> BisonReferences::getSelfNodes(
    const cursiv::AstNode& node, const cursiv::CancellationToken& token) const {
  const auto name = services.nameProvider->getName(node);
  if (!name) return {};
  std::vector<const cursiv::AstNode*> declarations;
  for (const auto* const other : node.getDocument()->parseResult.nodes()) {
    cursiv::throwIfCancelled(token);
    if (services.nameProvider->getName(*other) == name)
      declarations.push_back(other);
  }
  return declarations;
}

}  // namespace bison
