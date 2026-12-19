// Installs the services of the alef language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "alef/CoreServices.hpp"
#include "alef/generated/Alef/Module.hpp"
#include "alef/references/AlefScopeComputation.hpp"
#include "alef/validation/AlefValidator.hpp"

namespace alef {

void install_core_module(AlefCoreServices& services) {
  alef::generated::Alef::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<AlefScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace alef
