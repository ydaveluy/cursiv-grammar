#include "lark/validation/LarkDocumentValidator.hpp"

#include <string_view>

namespace lark {

std::optional<cursiv::Diagnostic> LarkDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (site.referenceText.find("__") != std::string_view::npos)
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace lark
