// Installs the services of the smiles language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "smiles/CoreServices.hpp"
#include "smiles/generated/Smiles/Module.hpp"
#include "smiles/validation/SmilesValidator.hpp"

namespace smiles {

void install_core_module(SmilesCoreServices& services) {
  smiles::generated::Smiles::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace smiles
