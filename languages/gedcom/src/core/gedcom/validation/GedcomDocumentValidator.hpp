#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace gedcom {

// A pointer to a missing record is a warning. `@VOID@` points nowhere on
// purpose, and the value of `CONT` or `CONC` is text.
class GedcomDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace gedcom
