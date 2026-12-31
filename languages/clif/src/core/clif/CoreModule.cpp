// Installs the services of the clif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "clif/CoreServices.hpp"
#include "clif/generated/Clif/Module.hpp"
#include "clif/validation/ClifValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace clif {

void install_core_module(ClifCoreServices& services) {
  clif::generated::Clif::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace clif
