// Installs the services of the dcm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "dcm/CoreServices.hpp"
#include "dcm/validation/DcmValidator.hpp"
#include "dcm/generated/Dcm/Module.hpp"

namespace dcm {

void install_core_module(DcmCoreServices& services) {
  dcm::generated::Dcm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace dcm
