// Installs the services of the cypher language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "cypher/CoreServices.hpp"
#include "cypher/generated/Cypher/Module.hpp"
#include "cypher/validation/CypherValidator.hpp"

namespace cypher {

void install_core_module(CypherCoreServices& services) {
  cypher::generated::Cypher::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cypher
