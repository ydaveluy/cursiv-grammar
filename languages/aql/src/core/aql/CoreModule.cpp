// Installs the services of the aql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "aql/CoreServices.hpp"
#include "aql/generated/Aql/Module.hpp"
#include "aql/validation/AqlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace aql {

void install_core_module(AqlCoreServices& services) {
  aql::generated::Aql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace aql
