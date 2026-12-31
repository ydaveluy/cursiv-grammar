// Installs the services of the logo language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "logo/CoreServices.hpp"
#include "logo/generated/Logo/Module.hpp"
#include "logo/validation/LogoValidator.hpp"

namespace logo {

void install_core_module(LogoCoreServices& services) {
  logo::generated::Logo::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace logo
