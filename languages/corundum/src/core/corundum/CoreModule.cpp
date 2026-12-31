// Installs the services of the corundum language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "corundum/CoreServices.hpp"
#include "corundum/generated/Corundum/Module.hpp"
#include "corundum/validation/CorundumValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace corundum {

void install_core_module(CorundumCoreServices& services) {
  corundum::generated::Corundum::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace corundum
