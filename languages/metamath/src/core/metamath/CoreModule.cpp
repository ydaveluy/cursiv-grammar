// Installs the services of the metamath language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "metamath/CoreServices.hpp"
#include "metamath/generated/Metamath/Module.hpp"
#include "metamath/validation/MetamathValidator.hpp"

namespace metamath {

void install_core_module(MetamathCoreServices& services) {
  metamath::generated::Metamath::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace metamath
