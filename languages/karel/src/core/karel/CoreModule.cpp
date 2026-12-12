// Installs the services of the karel language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "karel/CoreServices.hpp"
#include "karel/validation/KarelValidator.hpp"
#include "karel/generated/Karel/Module.hpp"

namespace karel {

void install_core_module(KarelCoreServices& services) {
  karel::generated::Karel::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace karel
