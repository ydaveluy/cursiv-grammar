// Installs the services of the edn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "edn/CoreServices.hpp"
#include "edn/generated/Edn/Module.hpp"
#include "edn/validation/EdnValidator.hpp"

namespace edn {

void install_core_module(EdnCoreServices& services) {
  edn::generated::Edn::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace edn
