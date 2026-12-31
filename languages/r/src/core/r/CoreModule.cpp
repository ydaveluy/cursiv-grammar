// Installs the services of the r language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "r/CoreServices.hpp"
#include "r/generated/R/Module.hpp"
#include "r/validation/RValidator.hpp"

namespace r {

void install_core_module(RCoreServices& services) {
  r::generated::R::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace r
