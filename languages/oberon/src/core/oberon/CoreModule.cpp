// Installs the services of the oberon language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "oberon/CoreServices.hpp"
#include "oberon/validation/OberonValidator.hpp"
#include "oberon/generated/Oberon/Module.hpp"

namespace oberon {

void install_core_module(OberonCoreServices& services) {
  oberon::generated::Oberon::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace oberon
