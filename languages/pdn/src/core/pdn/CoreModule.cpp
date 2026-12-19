// Installs the services of the pdn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pdn/CoreServices.hpp"
#include "pdn/generated/Pdn/Module.hpp"
#include "pdn/validation/PdnValidator.hpp"

namespace pdn {

void install_core_module(PdnCoreServices& services) {
  pdn::generated::Pdn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pdn
