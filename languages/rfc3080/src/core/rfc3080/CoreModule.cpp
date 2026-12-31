// Installs the services of the rfc3080 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rfc3080/CoreServices.hpp"
#include "rfc3080/generated/Rfc3080/Module.hpp"
#include "rfc3080/validation/Rfc3080Validator.hpp"

namespace rfc3080 {

void install_core_module(Rfc3080CoreServices& services) {
  rfc3080::generated::Rfc3080::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rfc3080
