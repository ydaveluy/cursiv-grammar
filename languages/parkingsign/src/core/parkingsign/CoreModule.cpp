// Installs the services of the parkingsign language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "parkingsign/CoreServices.hpp"
#include "parkingsign/generated/Parkingsign/Module.hpp"
#include "parkingsign/validation/ParkingsignValidator.hpp"

namespace parkingsign {

void install_core_module(ParkingsignCoreServices& services) {
  parkingsign::generated::Parkingsign::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace parkingsign
