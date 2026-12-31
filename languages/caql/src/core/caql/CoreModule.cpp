// Installs the services of the caql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "caql/CoreServices.hpp"
#include "caql/generated/Caql/Module.hpp"
#include "caql/validation/CaqlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace caql {

void install_core_module(CaqlCoreServices& services) {
  caql::generated::Caql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace caql
