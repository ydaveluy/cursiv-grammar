// Installs the services of the less language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "less/CoreServices.hpp"
#include "less/validation/LessValidator.hpp"
#include "less/generated/Less/Module.hpp"

namespace less {

void install_core_module(LessCoreServices& services) {
  less::generated::Less::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace less
