#include "spass/validation/SpassDocumentValidator.hpp"

#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/workspace/Document.hpp"
#include "spass/references/Positions.hpp"

namespace spass {
namespace {

// In a clause written with `||`, a name that is not declared is a variable.
bool isImplicitVariable(const ast::AppTerm& term) {
  if (!term.args.empty() || positionOf(term) != Position::argument)
    return false;
  for (const cursiv::AstNode* node = term.parent; node; node = node->parent)
    if (const auto* clause = cursiv::ast_cast<ast::Clause>(node))
      return static_cast<bool>(clause->plain);
  return false;
}

}  // namespace

std::optional<cursiv::Diagnostic> SpassDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  // `predicate(...)` is not checked, and a file that declares no symbol may be
  // included by one that does.
  const auto* const problem =
      site.getDocument()->parseResult.valueAs<ast::Problem>();
  if (cursiv::ast_cast<ast::PredDecl>(site.container) ||
      (problem && !problem->logicalPart->symbols))
    return std::nullopt;
  if (const auto* term = cursiv::ast_cast<ast::AppTerm>(site.container);
      term &&
      (positionOf(*term) == Position::label || isImplicitVariable(*term)))
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace spass
