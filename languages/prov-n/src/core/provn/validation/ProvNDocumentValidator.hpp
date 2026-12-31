#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace provn {

class ProvNDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  // Reports nothing for `prov:` and `xsd:`, which need no declaration.
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override {
    if (site.referenceText == "prov:" || site.referenceText == "xsd:")
      return std::nullopt;
    return DefaultDocumentValidator::linkingDiagnostic(site, why, range);
  }
};

}  // namespace provn
