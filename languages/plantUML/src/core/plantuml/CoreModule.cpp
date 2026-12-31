// Installs the services of the plantuml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "plantuml/CoreServices.hpp"
#include "plantuml/generated/PlantUML/Module.hpp"
#include "plantuml/validation/PlantUMLValidator.hpp"

namespace plantuml {

void install_core_module(PlantUMLCoreServices& services) {
  plantuml::generated::PlantUML::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace plantuml
