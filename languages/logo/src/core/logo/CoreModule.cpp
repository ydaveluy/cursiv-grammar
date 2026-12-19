// Installs the services of the logo language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "logo/CoreServices.hpp"
#include "logo/generated/Logo/Module.hpp"
#include "logo/validation/LogoValidator.hpp"

namespace logo {

void install_core_module(LogoCoreServices& services) {
  logo::generated::Logo::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace logo
