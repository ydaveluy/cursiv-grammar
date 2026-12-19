// Installs the services of the ctl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ctl/CoreServices.hpp"
#include "ctl/generated/Ctl/Module.hpp"
#include "ctl/validation/CtlValidator.hpp"

namespace ctl {

void install_core_module(CtlCoreServices& services) {
  ctl::generated::Ctl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ctl
