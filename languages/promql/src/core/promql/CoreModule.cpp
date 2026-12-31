// Installs the services of the promql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "promql/CoreServices.hpp"
#include "promql/generated/Promql/Module.hpp"
#include "promql/validation/PromqlValidator.hpp"

namespace promql {

void install_core_module(PromqlCoreServices& services) {
  promql::generated::Promql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace promql
