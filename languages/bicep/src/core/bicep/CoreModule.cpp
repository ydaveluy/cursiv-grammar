// Installs the services of the bicep language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bicep/CoreServices.hpp"
#include "bicep/validation/BicepValidator.hpp"
#include "bicep/generated/Bicep/Module.hpp"

namespace bicep {

void install_core_module(BicepCoreServices& services) {
  bicep::generated::Bicep::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bicep
