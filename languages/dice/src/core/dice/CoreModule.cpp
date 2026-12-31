// Installs the services of the dice language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "dice/CoreServices.hpp"
#include "dice/generated/Dice/Module.hpp"
#include "dice/validation/DiceValidator.hpp"

namespace dice {

void install_core_module(DiceCoreServices& services) {
  dice::generated::Dice::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace dice
