// Installs the services of the v language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "v/CoreServices.hpp"
#include "v/generated/V/Module.hpp"
#include "v/validation/VValidator.hpp"

namespace v {

void install_core_module(VCoreServices& services) {
  v::generated::V::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace v
