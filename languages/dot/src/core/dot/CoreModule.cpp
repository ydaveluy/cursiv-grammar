// Installs the services of the dot language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "dot/CoreServices.hpp"
#include "dot/generated/Dot/Module.hpp"
#include "dot/validation/DotValidator.hpp"

namespace dot {

void install_core_module(DotCoreServices& services) {
  dot::generated::Dot::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace dot
