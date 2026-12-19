// Installs the services of the edn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "edn/CoreServices.hpp"
#include "edn/generated/Edn/Module.hpp"
#include "edn/validation/EdnValidator.hpp"

namespace edn {

void install_core_module(EdnCoreServices& services) {
  edn::generated::Edn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace edn
