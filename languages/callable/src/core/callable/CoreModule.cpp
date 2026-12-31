// Installs the services of the callable language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "callable/CoreServices.hpp"
#include "callable/generated/Callable/Module.hpp"
#include "callable/validation/CallableValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace callable {

void install_core_module(CallableCoreServices& services) {
  callable::generated::Callable::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace callable
