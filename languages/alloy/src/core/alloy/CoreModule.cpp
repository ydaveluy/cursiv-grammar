// Installs the services of the alloy language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "alloy/CoreServices.hpp"
#include "alloy/validation/AlloyValidator.hpp"
#include "alloy/generated/Alloy/Module.hpp"

namespace alloy {

void install_core_module(AlloyCoreServices& services) {
  alloy::generated::Alloy::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace alloy
