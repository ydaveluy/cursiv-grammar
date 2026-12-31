#include "langium/validation/LangiumDocumentValidator.hpp"

#include "cursiv/workspace/Document.hpp"

namespace langium {

std::optional<cursiv::Diagnostic> LangiumDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (const auto* const document = site.getDocument();
      document != nullptr && !_imports.reach(*document)->complete)
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace langium
