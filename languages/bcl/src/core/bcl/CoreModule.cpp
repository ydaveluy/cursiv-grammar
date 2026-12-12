// Installs the services of the bcl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bcl/CoreServices.hpp"
#include "bcl/validation/BclValidator.hpp"
#include "bcl/generated/Bcl/Module.hpp"

namespace bcl {

void install_core_module(BclCoreServices& services) {
  bcl::generated::Bcl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bcl
