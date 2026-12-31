#pragma once

#include <optional>

#include "cursiv/utils/CaseFold.hpp"
#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace snobol {

// An unknown label is a warning, as it only fails when the jump runs.
class SnobolDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override {
    for (const auto* const builtin :
         {"RETURN", "FRETURN", "NRETURN", "ABORT", "CONTINUE", "SCONTINUE"})
      if (cursiv::foldedEqual(site.referenceText, builtin)) return std::nullopt;
    auto diagnostic =
        DefaultDocumentValidator::linkingDiagnostic(site, why, range);
    if (diagnostic) diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
    return diagnostic;
  }
};

}  // namespace snobol
