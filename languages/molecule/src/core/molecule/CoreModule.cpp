// Installs the services of the molecule language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "molecule/CoreServices.hpp"
#include "molecule/generated/Molecule/Module.hpp"
#include "molecule/validation/MoleculeValidator.hpp"

namespace molecule {

void install_core_module(MoleculeCoreServices& services) {
  molecule::generated::Molecule::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace molecule
