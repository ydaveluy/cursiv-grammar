#include "cobol85/validation/Cobol85DocumentValidator.hpp"

#include "cursiv/utils/CaseFold.hpp"

namespace cobol85 {

std::optional<cursiv::Diagnostic> Cobol85DocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (cursiv::foldedEqual(site.referenceText, "EIBCALEN")) return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace cobol85
