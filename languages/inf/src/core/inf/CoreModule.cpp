// Installs the services of the inf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "inf/CoreServices.hpp"
#include "inf/generated/Inf/Module.hpp"
#include "inf/validation/InfValidator.hpp"

namespace inf {

void install_core_module(InfCoreServices& services) {
  inf::generated::Inf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace inf
