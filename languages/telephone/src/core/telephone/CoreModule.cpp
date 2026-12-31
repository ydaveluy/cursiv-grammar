// Installs the services of the telephone language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "telephone/CoreServices.hpp"
#include "telephone/generated/Telephone/Module.hpp"
#include "telephone/validation/TelephoneValidator.hpp"

namespace telephone {

void install_core_module(TelephoneCoreServices& services) {
  telephone::generated::Telephone::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace telephone
