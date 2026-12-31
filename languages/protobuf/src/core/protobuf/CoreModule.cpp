// Installs the services of the protobuf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "protobuf/CoreServices.hpp"
#include "protobuf/generated/Protobuf/Module.hpp"
#include "protobuf/references/ProtobufScopeComputation.hpp"
#include "protobuf/references/ProtobufScopeProvider.hpp"
#include "protobuf/validation/ProtobufDocumentValidator.hpp"
#include "protobuf/validation/ProtobufValidator.hpp"

namespace protobuf {

void install_core_module(ProtobufCoreServices& services) {
  protobuf::generated::Protobuf::installGeneratedModule(services);
  services.imports = std::make_unique<ProtobufImports>(services);
  services.scopeComputation =
      std::make_unique<ProtobufScopeComputation>(services);
  services.scopeProvider = std::make_unique<ProtobufScopeProvider>(services);
  services.documentValidator =
      std::make_unique<ProtobufDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace protobuf
