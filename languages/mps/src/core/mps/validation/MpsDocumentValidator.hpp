#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace mps {

// An unknown row is not reported: lp_solve ignores its entries in silence.
class MpsDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo&, cursiv::LinkingErrorKind,
      cursiv::TextRange) const override {
    return std::nullopt;
  }
};

}  // namespace mps
