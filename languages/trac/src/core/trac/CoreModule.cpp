// Installs the services of the trac language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "trac/CoreServices.hpp"
#include "trac/generated/Trac/Module.hpp"
#include "trac/validation/TracValidator.hpp"

namespace trac {

void install_core_module(TracCoreServices& services) {
  trac::generated::Trac::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace trac
