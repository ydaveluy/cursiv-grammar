// Installs the services of the tinyc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tinyc/CoreServices.hpp"
#include "tinyc/generated/Tinyc/Module.hpp"
#include "tinyc/validation/TinycValidator.hpp"

namespace tinyc {

void install_core_module(TinycCoreServices& services) {
  tinyc::generated::Tinyc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tinyc
