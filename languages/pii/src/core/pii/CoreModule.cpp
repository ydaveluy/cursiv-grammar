// Installs the services of the pii language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "pii/CoreServices.hpp"
#include "pii/generated/Pii/Module.hpp"
#include "pii/validation/PiiValidator.hpp"

namespace pii {

void install_core_module(PiiCoreServices& services) {
  pii::generated::Pii::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pii
