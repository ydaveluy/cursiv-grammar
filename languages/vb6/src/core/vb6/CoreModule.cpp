// Installs the services of the vb6 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "vb6/CoreServices.hpp"
#include "vb6/generated/Vb6/Module.hpp"
#include "vb6/validation/Vb6Validator.hpp"

namespace vb6 {

void install_core_module(Vb6CoreServices& services) {
  vb6::generated::Vb6::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace vb6
