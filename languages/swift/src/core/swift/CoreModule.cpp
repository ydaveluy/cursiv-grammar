// Installs the services of the swift language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "swift/CoreServices.hpp"
#include "swift/validation/SwiftValidator.hpp"
#include "swift/generated/Swift/Module.hpp"

namespace swift {

void install_core_module(SwiftCoreServices& services) {
  swift::generated::Swift::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace swift
