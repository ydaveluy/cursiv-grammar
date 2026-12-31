// Installs the services of the orwell language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "orwell/CoreServices.hpp"
#include "orwell/generated/Orwell/Module.hpp"
#include "orwell/validation/OrwellValidator.hpp"

namespace orwell {

void install_core_module(OrwellCoreServices& services) {
  orwell::generated::Orwell::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace orwell
