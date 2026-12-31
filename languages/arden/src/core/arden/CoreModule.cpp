// Installs the services of the arden language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "arden/CoreServices.hpp"
#include "arden/generated/Arden/Module.hpp"
#include "arden/validation/ArdenValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace arden {

void install_core_module(ArdenCoreServices& services) {
  arden::generated::Arden::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace arden
