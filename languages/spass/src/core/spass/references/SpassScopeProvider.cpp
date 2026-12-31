#include "spass/references/SpassScopeProvider.hpp"

#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "spass/references/Positions.hpp"

namespace spass {

bool SpassScopeProvider::isVisible(
    const cursiv::ReferenceInfo& reference,
    const cursiv::AstNodeDescription& target) const {
  const auto* const term = cursiv::ast_cast<ast::AppTerm>(reference.container);
  if (!term) return true;
  switch (positionOf(*term)) {
    case Position::formula:
      return cursiv::ast_cast<ast::PredicateSpec>(target.node);
    case Position::argument:
      return !cursiv::ast_cast<ast::PredicateSpec>(target.node);
    case Position::label:
      break;
  }
  return false;
}

}  // namespace spass
