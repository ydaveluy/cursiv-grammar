// Installs the services of the robotwars language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "robotwars/CoreServices.hpp"
#include "robotwars/generated/Robotwars/Module.hpp"
#include "robotwars/validation/RobotwarsValidator.hpp"

namespace robotwars {

void install_core_module(RobotwarsCoreServices& services) {
  robotwars::generated::Robotwars::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace robotwars
