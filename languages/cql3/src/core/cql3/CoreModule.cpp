// Installs the services of the cql3 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cql3/CoreServices.hpp"
#include "cql3/generated/Cql3/Module.hpp"
#include "cql3/validation/Cql3Validator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cql3 {

void install_core_module(Cql3CoreServices& services) {
  cql3::generated::Cql3::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cql3
