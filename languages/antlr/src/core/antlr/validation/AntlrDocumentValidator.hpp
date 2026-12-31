#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace antlr {

// Reports the unknown names as ANTLR does.
class AntlrDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& reference, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace antlr
