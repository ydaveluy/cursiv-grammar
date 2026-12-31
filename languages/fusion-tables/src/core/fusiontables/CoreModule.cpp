// Installs the services of the fusiontables language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fusiontables/CoreServices.hpp"
#include "fusiontables/generated/FusionTables/Module.hpp"
#include "fusiontables/validation/FusionTablesValidator.hpp"

namespace fusiontables {

void install_core_module(FusionTablesCoreServices& services) {
  fusiontables::generated::FusionTables::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fusiontables
