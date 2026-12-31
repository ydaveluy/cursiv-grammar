#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace lark {

// Reports an unknown name, but not one with `__`: an import brings in such
// names that the file does not list.
class LarkDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;
};

}  // namespace lark
