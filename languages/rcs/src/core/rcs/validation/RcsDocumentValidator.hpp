#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"
#include "rcs/ast.hpp"

namespace rcs {

// A lock on a missing revision is a warning; any other missing one an error.
class RcsDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override {
    auto diagnostic =
        DefaultDocumentValidator::linkingDiagnostic(site, why, range);
    if (diagnostic && cursiv::ast_cast<ast::Lock>(site.container))
      diagnostic->severity = cursiv::DiagnosticSeverity::Warning;
    return diagnostic;
  }
};

}  // namespace rcs
