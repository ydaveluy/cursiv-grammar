#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace restructuredtext {

// An unknown name is no error: titles, footnotes and directives also declare
// names.
class RestructuredtextDocumentValidator final
    : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo&, cursiv::LinkingErrorKind,
      cursiv::TextRange) const override {
    return std::nullopt;
  }
};

}  // namespace restructuredtext
