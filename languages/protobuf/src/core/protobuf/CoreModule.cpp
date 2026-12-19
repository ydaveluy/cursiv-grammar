// Installs the services of the protobuf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "protobuf/CoreServices.hpp"
#include "protobuf/generated/Protobuf/Module.hpp"
#include "protobuf/validation/ProtobufValidator.hpp"

namespace protobuf {

void install_core_module(ProtobufCoreServices& services) {
  protobuf::generated::Protobuf::installGeneratedModule(services);
  services.imports = std::make_unique<ProtobufImports>(services);
  register_validation_checks(services);
}

}  // namespace protobuf
