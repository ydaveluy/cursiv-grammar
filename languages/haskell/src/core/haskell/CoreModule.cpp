// Installs the services of the haskell language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "haskell/CoreServices.hpp"
#include "haskell/generated/Haskell/Module.hpp"
#include "haskell/validation/HaskellValidator.hpp"

namespace haskell {

void install_core_module(HaskellCoreServices& services) {
  haskell::generated::Haskell::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace haskell
