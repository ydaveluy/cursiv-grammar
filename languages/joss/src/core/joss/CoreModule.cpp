// Installs the services of the joss language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "joss/CoreServices.hpp"
#include "joss/validation/JossValidator.hpp"
#include "joss/generated/Joss/Module.hpp"

namespace joss {

void install_core_module(JossCoreServices& services) {
  joss::generated::Joss::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace joss
