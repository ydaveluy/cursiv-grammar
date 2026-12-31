// Installs the services of the lcc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lcc/CoreServices.hpp"
#include "lcc/generated/Lcc/Module.hpp"
#include "lcc/validation/LccValidator.hpp"

namespace lcc {

void install_core_module(LccCoreServices& services) {
  lcc::generated::Lcc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lcc
