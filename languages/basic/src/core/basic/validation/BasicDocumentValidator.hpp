#pragma once

#include <optional>
#include <vector>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace basic {

// A missing line is an error for `GOTO` and `GOSUB` and a warning for the other
// jumps. A program with an `INCLUDE` may name its lines: none is reported.
class BasicDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

  std::vector<cursiv::Diagnostic> validateDocument(
      const cursiv::Document& document, const cursiv::CancellationToken& token,
      const cursiv::ValidationOptions& options = {}) const override;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace basic
