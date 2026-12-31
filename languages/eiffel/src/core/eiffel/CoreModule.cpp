// Installs the services of the eiffel language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "eiffel/CoreServices.hpp"
#include "eiffel/generated/Eiffel/Module.hpp"
#include "eiffel/validation/EiffelValidator.hpp"

namespace eiffel {

void install_core_module(EiffelCoreServices& services) {
  eiffel::generated::Eiffel::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace eiffel
