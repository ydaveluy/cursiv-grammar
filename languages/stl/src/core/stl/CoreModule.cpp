// Installs the services of the stl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "stl/CoreServices.hpp"
#include "stl/validation/StlValidator.hpp"
#include "stl/generated/Stl/Module.hpp"

namespace stl {

void install_core_module(StlCoreServices& services) {
  stl::generated::Stl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace stl
