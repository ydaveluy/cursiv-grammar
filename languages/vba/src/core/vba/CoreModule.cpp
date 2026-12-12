// Installs the services of the vba language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "vba/CoreServices.hpp"
#include "vba/validation/VbaValidator.hpp"
#include "vba/generated/Vba/Module.hpp"

namespace vba {

void install_core_module(VbaCoreServices& services) {
  vba::generated::Vba::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace vba
