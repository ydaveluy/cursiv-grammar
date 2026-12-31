#include "lolcode/validation/LolcodeDocumentValidator.hpp"

namespace lolcode {

std::optional<cursiv::Diagnostic> LolcodeDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (site.referenceText == "IT") return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace lolcode
