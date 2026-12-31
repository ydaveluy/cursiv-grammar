// Installs the services of the databank language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "databank/CoreServices.hpp"
#include "databank/generated/Databank/Module.hpp"
#include "databank/validation/DatabankValidator.hpp"

namespace databank {

void install_core_module(DatabankCoreServices& services) {
  databank::generated::Databank::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace databank
