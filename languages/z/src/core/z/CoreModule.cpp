// Installs the services of the z language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "z/CoreServices.hpp"
#include "z/validation/ZValidator.hpp"
#include "z/generated/Z/Module.hpp"

namespace z {

void install_core_module(ZCoreServices& services) {
  z::generated::Z::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace z
