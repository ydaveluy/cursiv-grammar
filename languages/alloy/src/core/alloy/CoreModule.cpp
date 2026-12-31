// Installs the services of the alloy language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "alloy/CoreServices.hpp"
#include "alloy/generated/Alloy/Module.hpp"
#include "alloy/validation/AlloyValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace alloy {

void install_core_module(AlloyCoreServices& services) {
  alloy::generated::Alloy::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace alloy
