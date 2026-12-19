// Installs the services of the turtle language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "turtle/CoreServices.hpp"
#include "turtle/generated/Turtle/Module.hpp"
#include "turtle/validation/TurtleValidator.hpp"

namespace turtle {

void install_core_module(TurtleCoreServices& services) {
  turtle::generated::Turtle::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace turtle
