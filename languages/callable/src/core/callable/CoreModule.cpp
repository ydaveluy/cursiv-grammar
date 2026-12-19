// Installs the services of the callable language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "callable/CoreServices.hpp"
#include "callable/generated/Callable/Module.hpp"
#include "callable/validation/CallableValidator.hpp"

namespace callable {

void install_core_module(CallableCoreServices& services) {
  callable::generated::Callable::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace callable
