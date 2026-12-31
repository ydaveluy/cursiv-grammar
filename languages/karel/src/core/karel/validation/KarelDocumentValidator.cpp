#include "karel/validation/KarelDocumentValidator.hpp"

#include "cursiv/utils/CaseFold.hpp"

namespace karel {

std::optional<cursiv::Diagnostic> KarelDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  for (const auto* const builtin :
       {"MOVE", "TURNLEFT", "PICKBEEPER", "PUTBEEPER", "TURNOFF"})
    if (cursiv::foldedEqual(site.referenceText, builtin)) return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace karel
