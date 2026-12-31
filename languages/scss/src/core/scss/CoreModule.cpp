// Installs the services of the scss language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "scss/CoreServices.hpp"
#include "scss/generated/Scss/Module.hpp"
#include "scss/validation/ScssValidator.hpp"

namespace scss {

void install_core_module(ScssCoreServices& services) {
  scss::generated::Scss::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace scss
