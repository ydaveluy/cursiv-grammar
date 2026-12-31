// Installs the services of the p language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "p/CoreServices.hpp"
#include "p/generated/P/Module.hpp"
#include "p/validation/PValidator.hpp"

namespace p {

void install_core_module(PCoreServices& services) {
  p::generated::P::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace p
