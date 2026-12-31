#pragma once

#include <optional>

#include "cursiv/utils/CaseFold.hpp"
#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace flowmatic {

// `W` is the working storage, which no `INPUT` or `OUTPUT` declares.
class FlowmaticDocumentValidator final
    : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override {
    if (cursiv::foldedEqual(site.referenceText, "W")) return std::nullopt;
    return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  }
};

}  // namespace flowmatic
