// Installs the services of the tnt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tnt/CoreServices.hpp"
#include "tnt/generated/Tnt/Module.hpp"
#include "tnt/validation/TntValidator.hpp"

namespace tnt {

void install_core_module(TntCoreServices& services) {
  tnt::generated::Tnt::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tnt
