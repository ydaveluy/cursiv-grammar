// Installs the services of the infosapient language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "infosapient/CoreServices.hpp"
#include "infosapient/generated/Infosapient/Module.hpp"
#include "infosapient/validation/InfosapientValidator.hpp"

namespace infosapient {

void install_core_module(InfosapientCoreServices& services) {
  infosapient::generated::Infosapient::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace infosapient
