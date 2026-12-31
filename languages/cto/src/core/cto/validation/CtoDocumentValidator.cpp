#include "cto/validation/CtoDocumentValidator.hpp"

#include "cto/references/CtoScopeProvider.hpp"
#include "cursiv/services/CoreServices.hpp"

namespace cto {

std::optional<cursiv::Diagnostic> CtoDocumentValidator::linkingDiagnostic(
    const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
    cursiv::TextRange range) const {
  if (static_cast<const CtoScopeProvider&>(*services.scopeProvider)
          .mayBeOutside(site))
    return std::nullopt;
  return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
}

}  // namespace cto
