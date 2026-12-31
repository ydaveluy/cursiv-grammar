// Installs the services of the creole language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "creole/CoreServices.hpp"
#include "creole/generated/Creole/Module.hpp"
#include "creole/validation/CreoleValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace creole {

void install_core_module(CreoleCoreServices& services) {
  creole::generated::Creole::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace creole
