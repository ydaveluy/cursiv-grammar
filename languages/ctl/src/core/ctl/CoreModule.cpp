// Installs the services of the ctl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "ctl/CoreServices.hpp"
#include "ctl/generated/Ctl/Module.hpp"
#include "ctl/validation/CtlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace ctl {

void install_core_module(CtlCoreServices& services) {
  ctl::generated::Ctl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ctl
