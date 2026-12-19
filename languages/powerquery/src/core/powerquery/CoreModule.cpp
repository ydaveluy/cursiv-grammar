// Installs the services of the powerquery language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "powerquery/CoreServices.hpp"
#include "powerquery/generated/Powerquery/Module.hpp"
#include "powerquery/validation/PowerqueryValidator.hpp"

namespace powerquery {

void install_core_module(PowerqueryCoreServices& services) {
  powerquery::generated::Powerquery::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace powerquery
