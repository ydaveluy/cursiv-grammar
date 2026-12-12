// Installs the services of the redcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "redcode/CoreServices.hpp"
#include "redcode/validation/RedcodeValidator.hpp"
#include "redcode/generated/Redcode/Module.hpp"

namespace redcode {

void install_core_module(RedcodeCoreServices& services) {
  redcode::generated::Redcode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace redcode
