// Installs the services of the abb language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "abb/CoreServices.hpp"
#include "abb/validation/AbbValidator.hpp"
#include "abb/generated/Abb/Module.hpp"

namespace abb {

void install_core_module(AbbCoreServices& services) {
  abb::generated::Abb::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace abb
