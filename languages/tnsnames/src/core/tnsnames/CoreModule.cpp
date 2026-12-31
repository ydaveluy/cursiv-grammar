// Installs the services of the tnsnames language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tnsnames/CoreServices.hpp"
#include "tnsnames/generated/Tnsnames/Module.hpp"
#include "tnsnames/validation/TnsnamesValidator.hpp"

namespace tnsnames {

void install_core_module(TnsnamesCoreServices& services) {
  tnsnames::generated::Tnsnames::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tnsnames
