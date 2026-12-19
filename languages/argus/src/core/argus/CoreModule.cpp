// Installs the services of the argus language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "argus/CoreServices.hpp"
#include "argus/generated/Argus/Module.hpp"
#include "argus/validation/ArgusValidator.hpp"

namespace argus {

void install_core_module(ArgusCoreServices& services) {
  argus::generated::Argus::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace argus
