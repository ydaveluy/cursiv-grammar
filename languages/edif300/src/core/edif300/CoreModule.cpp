// Installs the services of the edif300 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "edif300/CoreServices.hpp"
#include "edif300/generated/Edif300/Module.hpp"
#include "edif300/validation/Edif300Validator.hpp"

namespace edif300 {

void install_core_module(Edif300CoreServices& services) {
  edif300::generated::Edif300::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace edif300
