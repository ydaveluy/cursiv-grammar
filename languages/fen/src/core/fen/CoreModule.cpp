// Installs the services of the fen language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fen/CoreServices.hpp"
#include "fen/generated/Fen/Module.hpp"
#include "fen/validation/FenValidator.hpp"

namespace fen {

void install_core_module(FenCoreServices& services) {
  fen::generated::Fen::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fen
