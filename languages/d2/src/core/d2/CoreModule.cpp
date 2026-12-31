// Installs the services of the d2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "d2/CoreServices.hpp"
#include "d2/generated/D2/Module.hpp"
#include "d2/validation/D2Validator.hpp"

namespace d2 {

void install_core_module(D2CoreServices& services) {
  d2::generated::D2::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace d2
