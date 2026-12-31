#include "gff3/validation/Gff3DocumentValidator.hpp"

#include "gff3/ast.hpp"

namespace gff3 {

std::optional<cursiv::Diagnostic> Gff3DocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  auto diagnostic =
      DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  const auto* const attribute =
      cursiv::ast_cast<ast::Attribute>(site.container);
  if (diagnostic && attribute->key.ends_with("Derives_from"))
    diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
  return diagnostic;
}

}  // namespace gff3
