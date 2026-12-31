#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"
#include "langium/CoreServices.hpp"

namespace langium {

// Reports no unknown name while an import is missing from the workspace: the
// file it means could declare the name.
class LangiumDocumentValidator final : public cursiv::DefaultDocumentValidator {
 public:
  explicit LangiumDocumentValidator(const LangiumCoreServices& services)
      : DefaultDocumentValidator(services), _imports(*services.imports) {}

 protected:
  std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  const LangiumImports& _imports;
};

}  // namespace langium
