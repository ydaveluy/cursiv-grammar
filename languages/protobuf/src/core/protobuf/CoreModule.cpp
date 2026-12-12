// Installs the services of the protobuf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "protobuf/CoreServices.hpp"
#include "protobuf/validation/ProtobufValidator.hpp"
#include "protobuf/generated/Protobuf/Module.hpp"

namespace protobuf {

void install_core_module(ProtobufCoreServices& services) {
  protobuf::generated::Protobuf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace protobuf
