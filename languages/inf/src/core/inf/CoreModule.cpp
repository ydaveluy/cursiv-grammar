// Installs the services of the inf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "inf/CoreServices.hpp"
#include "inf/validation/InfValidator.hpp"
#include "inf/generated/Inf/Module.hpp"

namespace inf {

void install_core_module(InfCoreServices& services) {
  inf::generated::Inf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace inf
