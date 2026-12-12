// Installs the services of the rego language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "rego/CoreServices.hpp"
#include "rego/validation/RegoValidator.hpp"
#include "rego/generated/Rego/Module.hpp"

namespace rego {

void install_core_module(RegoCoreServices& services) {
  rego::generated::Rego::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace rego
