// Installs the services of the informix language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "informix/CoreServices.hpp"
#include "informix/generated/Informix/Module.hpp"
#include "informix/validation/InformixValidator.hpp"

namespace informix {

void install_core_module(InformixCoreServices& services) {
  informix::generated::Informix::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace informix
