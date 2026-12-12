// Installs the services of the tnt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tnt/CoreServices.hpp"
#include "tnt/validation/TntValidator.hpp"
#include "tnt/generated/Tnt/Module.hpp"

namespace tnt {

void install_core_module(TntCoreServices& services) {
  tnt::generated::Tnt::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tnt
