// Installs the services of the tinyc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tinyc/CoreServices.hpp"
#include "tinyc/validation/TinycValidator.hpp"
#include "tinyc/generated/Tinyc/Module.hpp"

namespace tinyc {

void install_core_module(TinycCoreServices& services) {
  tinyc::generated::Tinyc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tinyc
