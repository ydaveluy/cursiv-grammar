// Installs the services of the bcl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bcl/CoreServices.hpp"
#include "bcl/generated/Bcl/Module.hpp"
#include "bcl/validation/BclValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace bcl {

void install_core_module(BclCoreServices& services) {
  bcl::generated::Bcl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace bcl
