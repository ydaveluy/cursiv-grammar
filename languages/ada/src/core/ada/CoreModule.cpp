// Installs the services of the ada language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ada/CoreServices.hpp"
#include "ada/generated/Ada/Module.hpp"
#include "ada/validation/AdaValidator.hpp"

namespace ada {

void install_core_module(AdaCoreServices& services) {
  ada::generated::Ada::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ada
