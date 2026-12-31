#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace cto {

class CtoDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  // Reports no name that a namespace outside the workspace could declare.
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace cto
