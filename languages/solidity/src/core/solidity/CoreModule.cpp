// Installs the services of the solidity language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "solidity/CoreServices.hpp"
#include "solidity/generated/Solidity/Module.hpp"
#include "solidity/validation/SolidityValidator.hpp"

namespace solidity {

void install_core_module(SolidityCoreServices& services) {
  solidity::generated::Solidity::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace solidity
