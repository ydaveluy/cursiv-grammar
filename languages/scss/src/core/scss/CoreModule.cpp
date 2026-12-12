// Installs the services of the scss language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "scss/CoreServices.hpp"
#include "scss/validation/ScssValidator.hpp"
#include "scss/generated/Scss/Module.hpp"

namespace scss {

void install_core_module(ScssCoreServices& services) {
  scss::generated::Scss::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace scss
