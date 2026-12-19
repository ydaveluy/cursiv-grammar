// Installs the services of the trac language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "trac/CoreServices.hpp"
#include "trac/generated/Trac/Module.hpp"
#include "trac/validation/TracValidator.hpp"

namespace trac {

void install_core_module(TracCoreServices& services) {
  trac::generated::Trac::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace trac
