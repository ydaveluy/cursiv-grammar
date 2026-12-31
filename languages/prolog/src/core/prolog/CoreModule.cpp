// Installs the services of the prolog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "prolog/CoreServices.hpp"
#include "prolog/generated/Prolog/Module.hpp"
#include "prolog/validation/PrologValidator.hpp"

namespace prolog {

void install_core_module(PrologCoreServices& services) {
  prolog::generated::Prolog::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace prolog
