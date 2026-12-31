#include "yara/validation/YaraDocumentValidator.hpp"

#include "yara/ast.hpp"

namespace yara {

std::optional<cursiv::Diagnostic> YaraDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (cursiv::ast_cast<ast::NameRef>(site.container)) return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace yara
