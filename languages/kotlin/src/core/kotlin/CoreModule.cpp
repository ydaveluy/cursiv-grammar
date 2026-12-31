// Installs the services of the kotlin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "kotlin/CoreServices.hpp"
#include "kotlin/generated/Kotlin/Module.hpp"
#include "kotlin/validation/KotlinValidator.hpp"

namespace kotlin {

void install_core_module(KotlinCoreServices& services) {
  kotlin::generated::Kotlin::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace kotlin
