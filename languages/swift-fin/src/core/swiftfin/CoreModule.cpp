// Installs the services of the swiftfin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "swiftfin/CoreServices.hpp"
#include "swiftfin/generated/SwiftFin/Module.hpp"
#include "swiftfin/validation/SwiftFinValidator.hpp"

namespace swiftfin {

void install_core_module(SwiftFinCoreServices& services) {
  swiftfin::generated::SwiftFin::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace swiftfin
