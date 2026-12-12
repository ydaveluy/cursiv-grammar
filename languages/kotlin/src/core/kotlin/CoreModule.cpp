// Installs the services of the kotlin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "kotlin/CoreServices.hpp"
#include "kotlin/validation/KotlinValidator.hpp"
#include "kotlin/generated/Kotlin/Module.hpp"

namespace kotlin {

void install_core_module(KotlinCoreServices& services) {
  kotlin::generated::Kotlin::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace kotlin
