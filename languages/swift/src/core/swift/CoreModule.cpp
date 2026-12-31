// Installs the services of the swift language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "swift/CoreServices.hpp"
#include "swift/generated/Swift/Module.hpp"
#include "swift/validation/SwiftValidator.hpp"

namespace swift {

void install_core_module(SwiftCoreServices& services) {
  swift::generated::Swift::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace swift
