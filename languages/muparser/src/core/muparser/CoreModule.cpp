// Installs the services of the muparser language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "muparser/CoreServices.hpp"
#include "muparser/generated/Muparser/Module.hpp"
#include "muparser/validation/MuparserValidator.hpp"

namespace muparser {

void install_core_module(MuparserCoreServices& services) {
  muparser::generated::Muparser::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace muparser
