// Installs the services of the properties language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "properties/CoreServices.hpp"
#include "properties/generated/Properties/Module.hpp"
#include "properties/validation/PropertiesValidator.hpp"

namespace properties {

void install_core_module(PropertiesCoreServices& services) {
  properties::generated::Properties::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace properties
