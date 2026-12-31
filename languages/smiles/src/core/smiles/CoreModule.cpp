// Installs the services of the smiles language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "smiles/CoreServices.hpp"
#include "smiles/generated/Smiles/Module.hpp"
#include "smiles/validation/SmilesValidator.hpp"

namespace smiles {

void install_core_module(SmilesCoreServices& services) {
  smiles::generated::Smiles::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace smiles
