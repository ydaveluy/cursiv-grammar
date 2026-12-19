// Installs the services of the propcalc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "propcalc/CoreServices.hpp"
#include "propcalc/generated/Propcalc/Module.hpp"
#include "propcalc/validation/PropcalcValidator.hpp"

namespace propcalc {

void install_core_module(PropcalcCoreServices& services) {
  propcalc::generated::Propcalc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace propcalc
