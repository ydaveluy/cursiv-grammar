// Installs the services of the apex language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "apex/CoreServices.hpp"
#include "apex/generated/Apex/Module.hpp"
#include "apex/validation/ApexValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace apex {

void install_core_module(ApexCoreServices& services) {
  apex::generated::Apex::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace apex
