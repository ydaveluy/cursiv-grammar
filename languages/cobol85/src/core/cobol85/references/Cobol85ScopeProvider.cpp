#include "cobol85/references/Cobol85ScopeProvider.hpp"

#include <algorithm>

#include "cobol85/ast.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"

namespace cobol85 {

namespace {

// A level number without its leading zeros: `01` and `1` are one level.
std::string_view levelOf(const cursiv::AstNode& node) {
  const auto level = cursiv::ast_cast<const ast::DataItem>(&node)->level;
  return level.substr(std::min(level.find_first_not_of('0'), level.size()));
}

}  // namespace

const cursiv::AstNodeDescription* Cobol85ScopeProvider::getScopeEntry(
    const cursiv::ReferenceInfo& reference, std::string_view name) const {
  const cursiv::AstNodeDescription* last = nullptr;
  (void)visitScopeEntries(reference, name,
                          [&](const cursiv::AstNodeDescription& entry) {
                            last = &entry;
                            return true;
                          });
  return last;
}

bool Cobol85ScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  if (reference.propertyName() == "occursDependingOn") return true;
  // Post-order numbers: a lower one stands wholly above the reference.
  if (target.symbolId >= reference.container->cstNodeId) return false;
  return reference.propertyName() != "redefines" ||
         levelOf(*target.node) == levelOf(*reference.container);
}

}  // namespace cobol85
