// Installs the services of the turing language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "turing/CoreServices.hpp"
#include "turing/generated/Turing/Module.hpp"
#include "turing/validation/TuringValidator.hpp"

namespace turing {

void install_core_module(TuringCoreServices& services) {
  turing::generated::Turing::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace turing
