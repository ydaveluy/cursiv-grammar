// Installs the services of the turtledoc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "turtledoc/CoreServices.hpp"
#include "turtledoc/generated/TurtleDoc/Module.hpp"
#include "turtledoc/references/TurtleDocScopeProvider.hpp"
#include "turtledoc/validation/TurtleDocValidator.hpp"

namespace turtledoc {

void install_core_module(TurtleDocCoreServices& services) {
  turtledoc::generated::TurtleDoc::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<TurtleDocScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace turtledoc
