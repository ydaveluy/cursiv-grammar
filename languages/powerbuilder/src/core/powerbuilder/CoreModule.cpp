// Installs the services of the powerbuilder language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "powerbuilder/CoreServices.hpp"
#include "powerbuilder/validation/PowerbuilderValidator.hpp"
#include "powerbuilder/generated/Powerbuilder/Module.hpp"

namespace powerbuilder {

void install_core_module(PowerbuilderCoreServices& services) {
  powerbuilder::generated::Powerbuilder::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace powerbuilder
