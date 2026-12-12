// Installs the services of the creole language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "creole/CoreServices.hpp"
#include "creole/validation/CreoleValidator.hpp"
#include "creole/generated/Creole/Module.hpp"

namespace creole {

void install_core_module(CreoleCoreServices& services) {
  creole::generated::Creole::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace creole
