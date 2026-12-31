#include "gedcom/validation/GedcomDocumentValidator.hpp"

#include "gedcom/ast.hpp"

namespace gedcom {

std::optional<cursiv::Diagnostic> GedcomDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  const auto* const line = cursiv::ast_cast<ast::Line>(site.container);
  if (site.referenceText == "@VOID@" || line->tag == "CONT" ||
      line->tag == "CONC")
    return std::nullopt;
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace gedcom
