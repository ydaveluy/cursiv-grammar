// Installs the services of the d2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "d2/CoreServices.hpp"
#include "d2/validation/D2Validator.hpp"
#include "d2/generated/D2/Module.hpp"

namespace d2 {

void install_core_module(D2CoreServices& services) {
  d2::generated::D2::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace d2
