// Installs the services of the stellaris language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "stellaris/CoreServices.hpp"
#include "stellaris/generated/Stellaris/Module.hpp"
#include "stellaris/validation/StellarisValidator.hpp"

namespace stellaris {

void install_core_module(StellarisCoreServices& services) {
  stellaris::generated::Stellaris::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace stellaris
