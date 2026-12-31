// Installs the services of the algol60 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "algol60/CoreServices.hpp"
#include "algol60/generated/Algol60/Module.hpp"
#include "algol60/validation/Algol60Validator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace algol60 {

void install_core_module(Algol60CoreServices& services) {
  algol60::generated::Algol60::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace algol60
