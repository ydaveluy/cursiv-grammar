// Installs the services of the velocity language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "velocity/CoreServices.hpp"
#include "velocity/generated/Velocity/Module.hpp"
#include "velocity/validation/VelocityValidator.hpp"

namespace velocity {

void install_core_module(VelocityCoreServices& services) {
  velocity::generated::Velocity::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace velocity
