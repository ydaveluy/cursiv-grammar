// Installs the services of the kirikiritjs language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "kirikiritjs/CoreServices.hpp"
#include "kirikiritjs/generated/KirikiriTjs/Module.hpp"
#include "kirikiritjs/validation/KirikiriTjsValidator.hpp"

namespace kirikiritjs {

void install_core_module(KirikiriTjsCoreServices& services) {
  kirikiritjs::generated::KirikiriTjs::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace kirikiritjs
