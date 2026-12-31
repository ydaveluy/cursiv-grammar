#pragma once

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace wat {

// An unknown `$name` is an error where it is linked, and passes elsewhere.
class WatDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace wat
