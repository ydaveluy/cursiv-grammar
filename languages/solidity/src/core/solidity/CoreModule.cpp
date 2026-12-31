// Installs the services of the solidity language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "solidity/CoreServices.hpp"
#include "solidity/generated/Solidity/Module.hpp"
#include "solidity/validation/SolidityValidator.hpp"

namespace solidity {

void install_core_module(SolidityCoreServices& services) {
  solidity::generated::Solidity::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace solidity
