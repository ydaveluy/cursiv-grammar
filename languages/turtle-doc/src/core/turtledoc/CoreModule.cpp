// Installs the services of the turtledoc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "turtledoc/CoreServices.hpp"
#include "turtledoc/validation/TurtleDocValidator.hpp"
#include "turtledoc/generated/TurtleDoc/Module.hpp"

namespace turtledoc {

void install_core_module(TurtleDocCoreServices& services) {
  turtledoc::generated::TurtleDoc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace turtledoc
