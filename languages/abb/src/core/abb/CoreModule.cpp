// Installs the services of the abb language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "abb/CoreServices.hpp"
#include "abb/generated/Abb/Module.hpp"
#include "abb/validation/AbbValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace abb {

void install_core_module(AbbCoreServices& services) {
  abb::generated::Abb::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace abb
