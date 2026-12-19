// Installs the services of the thrift language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "thrift/CoreServices.hpp"
#include "thrift/generated/Thrift/Module.hpp"
#include "thrift/validation/ThriftValidator.hpp"

namespace thrift {

void install_core_module(ThriftCoreServices& services) {
  thrift::generated::Thrift::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace thrift
