#include "wat/validation/WatDocumentValidator.hpp"

#include "wat/references/WatScopeProvider.hpp"

namespace wat {

std::optional<cursiv::Diagnostic> WatDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (const auto* use = cursiv::ast_cast<ast::Use>(site.container)) {
    if (nameSpaceOf(*use) == NameSpace::None) return std::nullopt;
    // A wrong label after `end` or `else` has its own check.
    const auto* instr = cursiv::ast_cast<ast::Instr>(use->parent);
    if (instr && instr->endLabel == use) return std::nullopt;
  }
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace wat
