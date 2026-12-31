// Installs the services of the teal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "teal/CoreServices.hpp"
#include "teal/generated/Teal/Module.hpp"
#include "teal/validation/TealValidator.hpp"

namespace teal {

void install_core_module(TealCoreServices& services) {
  teal::generated::Teal::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace teal
