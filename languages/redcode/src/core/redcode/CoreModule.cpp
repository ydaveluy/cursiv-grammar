// Installs the services of the redcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "redcode/CoreServices.hpp"
#include "redcode/generated/Redcode/Module.hpp"
#include "redcode/validation/RedcodeValidator.hpp"

namespace redcode {

void install_core_module(RedcodeCoreServices& services) {
  redcode::generated::Redcode::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace redcode
