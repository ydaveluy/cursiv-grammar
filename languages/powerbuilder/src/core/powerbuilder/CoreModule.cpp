// Installs the services of the powerbuilder language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "powerbuilder/CoreServices.hpp"
#include "powerbuilder/generated/Powerbuilder/Module.hpp"
#include "powerbuilder/validation/PowerbuilderValidator.hpp"

namespace powerbuilder {

void install_core_module(PowerbuilderCoreServices& services) {
  powerbuilder::generated::Powerbuilder::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace powerbuilder
