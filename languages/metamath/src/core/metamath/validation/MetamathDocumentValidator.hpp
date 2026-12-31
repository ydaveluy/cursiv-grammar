#pragma once

#include "cursiv/utils/DocumentCache.hpp"
#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace metamath {

// An unknown name is an error, unless an include may declare it.
class MetamathDocumentValidator final
    : public cursiv::DefaultDocumentValidator {
 public:
  explicit MetamathDocumentValidator(const cursiv::CoreServices& services)
      : DefaultDocumentValidator(services),
        _includes(shared, cursiv::DocumentState::Linked) {}

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  cursiv::DocumentCache<bool> _includes;
};

}  // namespace metamath
