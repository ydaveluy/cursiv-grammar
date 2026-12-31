// Installs the services of the turtle language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "turtle/CoreServices.hpp"
#include "turtle/generated/Turtle/Module.hpp"
#include "turtle/references/TurtleScopeProvider.hpp"
#include "turtle/validation/TurtleValidator.hpp"

namespace turtle {

void install_core_module(TurtleCoreServices& services) {
  turtle::generated::Turtle::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<TurtleScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace turtle
