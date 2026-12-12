// Installs the services of the dice language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "dice/CoreServices.hpp"
#include "dice/validation/DiceValidator.hpp"
#include "dice/generated/Dice/Module.hpp"

namespace dice {

void install_core_module(DiceCoreServices& services) {
  dice::generated::Dice::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace dice
