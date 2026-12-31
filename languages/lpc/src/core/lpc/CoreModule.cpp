// Installs the services of the lpc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lpc/CoreServices.hpp"
#include "lpc/generated/Lpc/Module.hpp"
#include "lpc/validation/LpcValidator.hpp"

namespace lpc {

void install_core_module(LpcCoreServices& services) {
  lpc::generated::Lpc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lpc
