// Installs the services of the molecule language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "molecule/CoreServices.hpp"
#include "molecule/generated/Molecule/Module.hpp"
#include "molecule/validation/MoleculeValidator.hpp"

namespace molecule {

void install_core_module(MoleculeCoreServices& services) {
  molecule::generated::Molecule::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace molecule
