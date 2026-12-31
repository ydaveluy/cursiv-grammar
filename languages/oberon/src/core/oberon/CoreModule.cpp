// Installs the services of the oberon language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "oberon/CoreServices.hpp"
#include "oberon/generated/Oberon/Module.hpp"
#include "oberon/validation/OberonValidator.hpp"

namespace oberon {

void install_core_module(OberonCoreServices& services) {
  oberon::generated::Oberon::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace oberon
