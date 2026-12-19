// Installs the services of the wat language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "wat/CoreServices.hpp"
#include "wat/generated/Wat/Module.hpp"
#include "wat/validation/WatValidator.hpp"

namespace wat {

void install_core_module(WatCoreServices& services) {
  wat::generated::Wat::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace wat
