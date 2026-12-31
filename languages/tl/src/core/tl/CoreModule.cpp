// Installs the services of the tl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "tl/CoreServices.hpp"
#include "tl/generated/Tl/Module.hpp"
#include "tl/validation/TlValidator.hpp"

namespace tl {

void install_core_module(TlCoreServices& services) {
  tl::generated::Tl::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace tl
