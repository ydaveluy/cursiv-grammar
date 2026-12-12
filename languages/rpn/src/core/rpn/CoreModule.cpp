// Installs the services of the rpn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "rpn/CoreServices.hpp"
#include "rpn/validation/RpnValidator.hpp"
#include "rpn/generated/Rpn/Module.hpp"

namespace rpn {

void install_core_module(RpnCoreServices& services) {
  rpn::generated::Rpn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace rpn
