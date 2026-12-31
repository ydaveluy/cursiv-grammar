// Installs the services of the datalog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "datalog/CoreServices.hpp"
#include "datalog/generated/Datalog/Module.hpp"
#include "datalog/validation/DatalogValidator.hpp"

namespace datalog {

void install_core_module(DatalogCoreServices& services) {
  datalog::generated::Datalog::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace datalog
