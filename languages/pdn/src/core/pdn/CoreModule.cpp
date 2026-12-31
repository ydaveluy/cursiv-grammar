// Installs the services of the pdn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "pdn/CoreServices.hpp"
#include "pdn/generated/Pdn/Module.hpp"
#include "pdn/validation/PdnValidator.hpp"

namespace pdn {

void install_core_module(PdnCoreServices& services) {
  pdn::generated::Pdn::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pdn
