// Installs the services of the stl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "stl/CoreServices.hpp"
#include "stl/generated/Stl/Module.hpp"
#include "stl/validation/StlValidator.hpp"

namespace stl {

void install_core_module(StlCoreServices& services) {
  stl::generated::Stl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace stl
