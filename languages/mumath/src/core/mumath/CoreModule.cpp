// Installs the services of the mumath language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "mumath/CoreServices.hpp"
#include "mumath/generated/Mumath/Module.hpp"
#include "mumath/validation/MumathValidator.hpp"

namespace mumath {

void install_core_module(MumathCoreServices& services) {
  mumath::generated::Mumath::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace mumath
