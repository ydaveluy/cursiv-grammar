// Installs the services of the cookie language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cookie/CoreServices.hpp"
#include "cookie/validation/CookieValidator.hpp"
#include "cookie/generated/Cookie/Module.hpp"

namespace cookie {

void install_core_module(CookieCoreServices& services) {
  cookie::generated::Cookie::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cookie
