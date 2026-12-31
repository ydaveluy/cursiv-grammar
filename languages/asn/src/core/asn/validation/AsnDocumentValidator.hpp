#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace asn {

// An unknown name is an error, but for a built-in type, a value read as an
// actual parameter, and a name of a module that is not in the workspace. An
// imported name is reported on an `IMPORTS` line only.
class AsnDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace asn
