// Installs the services of the parkingsign language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "parkingsign/CoreServices.hpp"
#include "parkingsign/generated/Parkingsign/Module.hpp"
#include "parkingsign/validation/ParkingsignValidator.hpp"

namespace parkingsign {

void install_core_module(ParkingsignCoreServices& services) {
  parkingsign::generated::Parkingsign::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace parkingsign
