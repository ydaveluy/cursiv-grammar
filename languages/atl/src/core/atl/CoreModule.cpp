// Installs the services of the atl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "atl/CoreServices.hpp"
#include "atl/generated/Atl/Module.hpp"
#include "atl/validation/AtlValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace atl {

void install_core_module(AtlCoreServices& services) {
  atl::generated::Atl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace atl
