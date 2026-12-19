// Installs the services of the b language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "b/CoreServices.hpp"
#include "b/generated/B/Module.hpp"
#include "b/validation/BValidator.hpp"

namespace b {

void install_core_module(BCoreServices& services) {
  b::generated::B::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace b
