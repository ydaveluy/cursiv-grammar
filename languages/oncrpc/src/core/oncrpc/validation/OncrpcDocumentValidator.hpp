#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"

namespace oncrpc {

// An unknown name is not reported: `rpcgen` copies it to the C code, where a
// header may declare it.
class OncrpcDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  using DefaultDocumentValidator::DefaultDocumentValidator;

 protected:
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo&, cursiv::LinkingErrorKind,
      cursiv::TextRange) const override {
    return std::nullopt;
  }
};

}  // namespace oncrpc
