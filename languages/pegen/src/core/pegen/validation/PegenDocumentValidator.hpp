#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace pegen {

// Reports an unknown rule, but not the name of a token, and none in a file that
// may get rules from a file that is not at hand.
class PegenDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  [[nodiscard]] bool mayMissRules(const cursiv::Document& document) const;
};

}  // namespace pegen
