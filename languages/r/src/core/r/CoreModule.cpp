// Installs the services of the r language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "r/CoreServices.hpp"
#include "r/validation/RValidator.hpp"
#include "r/generated/R/Module.hpp"

namespace r {

void install_core_module(RCoreServices& services) {
  r::generated::R::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace r
