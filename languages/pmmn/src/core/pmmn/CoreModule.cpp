// Installs the services of the pmmn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pmmn/CoreServices.hpp"
#include "pmmn/generated/Pmmn/Module.hpp"
#include "pmmn/validation/PmmnValidator.hpp"

namespace pmmn {

void install_core_module(PmmnCoreServices& services) {
  pmmn::generated::Pmmn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pmmn
