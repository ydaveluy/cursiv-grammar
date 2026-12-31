#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace bibtex {

// Warns about an undefined name, as BibTeX does, unless a standard style
// defines it.
class BibtexDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace bibtex
