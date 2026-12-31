// Installs the services of the pike language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "pike/CoreServices.hpp"
#include "pike/generated/Pike/Module.hpp"
#include "pike/validation/PikeValidator.hpp"

namespace pike {

void install_core_module(PikeCoreServices& services) {
  pike::generated::Pike::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pike
