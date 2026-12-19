// Installs the services of the haskell language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "haskell/CoreServices.hpp"
#include "haskell/generated/Haskell/Module.hpp"
#include "haskell/validation/HaskellValidator.hpp"

namespace haskell {

void install_core_module(HaskellCoreServices& services) {
  haskell::generated::Haskell::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace haskell
