// Installs the services of the idl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "idl/CoreServices.hpp"
#include "idl/validation/IdlValidator.hpp"
#include "idl/generated/Idl/Module.hpp"

namespace idl {

void install_core_module(IdlCoreServices& services) {
  idl::generated::Idl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace idl
