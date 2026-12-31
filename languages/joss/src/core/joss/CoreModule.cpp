// Installs the services of the joss language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "joss/CoreServices.hpp"
#include "joss/generated/Joss/Module.hpp"
#include "joss/validation/JossValidator.hpp"

namespace joss {

void install_core_module(JossCoreServices& services) {
  joss::generated::Joss::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace joss
