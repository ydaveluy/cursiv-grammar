// Installs the services of the squirrel language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "squirrel/CoreServices.hpp"
#include "squirrel/generated/Squirrel/Module.hpp"
#include "squirrel/validation/SquirrelValidator.hpp"

namespace squirrel {

void install_core_module(SquirrelCoreServices& services) {
  squirrel::generated::Squirrel::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace squirrel
