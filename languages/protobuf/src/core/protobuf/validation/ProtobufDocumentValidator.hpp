#pragma once

#include <optional>

#include "cursiv/validation/DefaultDocumentValidator.hpp"
#include "protobuf/CoreServices.hpp"

namespace protobuf {

class ProtobufDocumentValidator final
    : public cursiv::DefaultDocumentValidator {
 public:
  explicit ProtobufDocumentValidator(const ProtobufCoreServices& services)
      : DefaultDocumentValidator(services), _imports(*services.imports) {}

 protected:
  // Reports no unknown name while an import is missing from the workspace or
  // ambiguous: the file it means could declare the name.
  [[nodiscard]] std::optional<cursiv::Diagnostic> linkingDiagnostic(
      const cursiv::ReferenceInfo& site, cursiv::LinkingErrorKind why,
      cursiv::TextRange range) const override;

 private:
  const ProtobufImports& _imports;
};

}  // namespace protobuf
