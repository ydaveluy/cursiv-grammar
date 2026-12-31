// Installs the services of the ada language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "ada/CoreServices.hpp"
#include "ada/generated/Ada/Module.hpp"
#include "ada/validation/AdaValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace ada {

void install_core_module(AdaCoreServices& services) {
  ada::generated::Ada::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ada
