// Installs the services of the cto language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cto/CoreServices.hpp"
#include "cto/validation/CtoValidator.hpp"
#include "cto/generated/Cto/Module.hpp"

namespace cto {

void install_core_module(CtoCoreServices& services) {
  cto::generated::Cto::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cto
