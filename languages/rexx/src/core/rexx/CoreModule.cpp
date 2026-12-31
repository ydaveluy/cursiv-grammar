// Installs the services of the rexx language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rexx/CoreServices.hpp"
#include "rexx/generated/Rexx/Module.hpp"
#include "rexx/validation/RexxValidator.hpp"

namespace rexx {

void install_core_module(RexxCoreServices& services) {
  rexx::generated::Rexx::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rexx
