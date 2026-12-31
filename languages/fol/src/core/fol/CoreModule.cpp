// Installs the services of the fol language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fol/CoreServices.hpp"
#include "fol/generated/Fol/Module.hpp"
#include "fol/validation/FolValidator.hpp"

namespace fol {

void install_core_module(FolCoreServices& services) {
  fol::generated::Fol::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fol
