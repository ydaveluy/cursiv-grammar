// Installs the services of the edif300 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "edif300/CoreServices.hpp"
#include "edif300/validation/Edif300Validator.hpp"
#include "edif300/generated/Edif300/Module.hpp"

namespace edif300 {

void install_core_module(Edif300CoreServices& services) {
  edif300::generated::Edif300::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace edif300
