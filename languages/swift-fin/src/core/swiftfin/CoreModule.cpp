// Installs the services of the swiftfin language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "swiftfin/CoreServices.hpp"
#include "swiftfin/validation/SwiftFinValidator.hpp"
#include "swiftfin/generated/SwiftFin/Module.hpp"

namespace swiftfin {

void install_core_module(SwiftFinCoreServices& services) {
  swiftfin::generated::SwiftFin::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace swiftfin
