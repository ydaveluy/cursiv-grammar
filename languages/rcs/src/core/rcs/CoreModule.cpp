// Installs the services of the rcs language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "rcs/CoreServices.hpp"
#include "rcs/generated/Rcs/Module.hpp"
#include "rcs/validation/RcsValidator.hpp"

namespace rcs {

void install_core_module(RcsCoreServices& services) {
  rcs::generated::Rcs::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace rcs
