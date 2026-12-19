// Installs the services of the aspectj language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "aspectj/CoreServices.hpp"
#include "aspectj/generated/Aspectj/Module.hpp"
#include "aspectj/validation/AspectjValidator.hpp"

namespace aspectj {

void install_core_module(AspectjCoreServices& services) {
  aspectj::generated::Aspectj::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace aspectj
