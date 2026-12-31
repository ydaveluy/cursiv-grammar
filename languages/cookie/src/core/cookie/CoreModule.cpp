// Installs the services of the cookie language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cookie/CoreServices.hpp"
#include "cookie/generated/Cookie/Module.hpp"
#include "cookie/validation/CookieValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cookie {

void install_core_module(CookieCoreServices& services) {
  cookie::generated::Cookie::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cookie
