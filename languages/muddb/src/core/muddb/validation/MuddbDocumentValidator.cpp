#include "muddb/validation/MuddbDocumentValidator.hpp"

namespace muddb {

std::optional<cursiv::Diagnostic> MuddbDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  const auto number = site.referenceText;
  if (number.empty() || number.find_first_not_of("0123456789") != number.npos)
    return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace muddb
