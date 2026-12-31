// Installs the services of the ltl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ltl/CoreServices.hpp"
#include "ltl/generated/Ltl/Module.hpp"
#include "ltl/validation/LtlValidator.hpp"

namespace ltl {

void install_core_module(LtlCoreServices& services) {
  ltl::generated::Ltl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ltl
