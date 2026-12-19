// Installs the services of the jpa language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "jpa/CoreServices.hpp"
#include "jpa/generated/Jpa/Module.hpp"
#include "jpa/validation/JpaValidator.hpp"

namespace jpa {

void install_core_module(JpaCoreServices& services) {
  jpa::generated::Jpa::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace jpa
