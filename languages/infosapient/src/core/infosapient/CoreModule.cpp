// Installs the services of the infosapient language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "infosapient/CoreServices.hpp"
#include "infosapient/generated/Infosapient/Module.hpp"
#include "infosapient/validation/InfosapientValidator.hpp"

namespace infosapient {

void install_core_module(InfosapientCoreServices& services) {
  infosapient::generated::Infosapient::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace infosapient
