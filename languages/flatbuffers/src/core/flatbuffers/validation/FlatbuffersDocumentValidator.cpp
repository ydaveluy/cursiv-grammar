#include "flatbuffers/validation/FlatbuffersDocumentValidator.hpp"

#include "cursiv/workspace/Document.hpp"

namespace flatbuffers {

std::optional<cursiv::Diagnostic>
FlatbuffersDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (const auto* const document = site.getDocument();
      document != nullptr && !_includes.of(*document)->complete)
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace flatbuffers
