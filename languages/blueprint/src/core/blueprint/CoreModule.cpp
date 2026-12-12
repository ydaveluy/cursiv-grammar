// Installs the services of the blueprint language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "blueprint/CoreServices.hpp"
#include "blueprint/validation/BlueprintValidator.hpp"
#include "blueprint/generated/Blueprint/Module.hpp"

namespace blueprint {

void install_core_module(BlueprintCoreServices& services) {
  blueprint::generated::Blueprint::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace blueprint
