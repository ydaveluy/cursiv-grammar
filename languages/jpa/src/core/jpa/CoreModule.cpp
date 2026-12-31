// Installs the services of the jpa language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "jpa/CoreServices.hpp"
#include "jpa/generated/Jpa/Module.hpp"
#include "jpa/validation/JpaValidator.hpp"

namespace jpa {

void install_core_module(JpaCoreServices& services) {
  jpa::generated::Jpa::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace jpa
