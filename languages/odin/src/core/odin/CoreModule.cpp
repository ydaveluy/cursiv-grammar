// Installs the services of the odin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "odin/CoreServices.hpp"
#include "odin/validation/OdinValidator.hpp"
#include "odin/generated/Odin/Module.hpp"

namespace odin {

void install_core_module(OdinCoreServices& services) {
  odin::generated::Odin::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace odin
