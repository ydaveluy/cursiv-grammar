// Installs the services of the blueprint language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "blueprint/CoreServices.hpp"
#include "blueprint/generated/Blueprint/Module.hpp"
#include "blueprint/validation/BlueprintValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace blueprint {

void install_core_module(BlueprintCoreServices& services) {
  blueprint::generated::Blueprint::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace blueprint
