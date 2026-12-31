#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"
#include "flatbuffers/CoreServices.hpp"

namespace flatbuffers {

class FlatbuffersDocumentValidator final
    : public cursiv::DefaultDocumentValidator {
 public:
  explicit FlatbuffersDocumentValidator(const FlatbuffersCoreServices& services)
      : DefaultDocumentValidator(services), _includes(*services.includes) {}

 protected:
  // Reports no unknown name while an included file is not in the workspace: it
  // could declare the name.
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  const FlatbuffersIncludes& _includes;
};

}  // namespace flatbuffers
