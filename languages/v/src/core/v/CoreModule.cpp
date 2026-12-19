// Installs the services of the v language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "v/CoreServices.hpp"
#include "v/generated/V/Module.hpp"
#include "v/validation/VValidator.hpp"

namespace v {

void install_core_module(VCoreServices& services) {
  v::generated::V::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace v
