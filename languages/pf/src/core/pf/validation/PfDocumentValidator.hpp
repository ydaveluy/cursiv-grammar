#pragma once

#include "cursiv/utils/DocumentCache.hpp"
#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace pf {

// An unknown macro is an error, unless an include may set it. An unknown table
// is no error: pf creates tables as it runs.
class PfDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  explicit PfDocumentValidator(const cursiv::CoreServices& services)
      : DefaultDocumentValidator(services),
        _includes(shared, cursiv::DocumentState::Linked) {}

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  cursiv::DocumentCache<bool> _includes;
};

}  // namespace pf
