// Installs the services of the cql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cql/CoreServices.hpp"
#include "cql/generated/Cql/Module.hpp"
#include "cql/validation/CqlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cql {

void install_core_module(CqlCoreServices& services) {
  cql::generated::Cql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cql
