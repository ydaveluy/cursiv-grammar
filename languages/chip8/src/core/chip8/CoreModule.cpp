// Installs the services of the chip8 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "chip8/CoreServices.hpp"
#include "chip8/generated/Chip8/Module.hpp"
#include "chip8/validation/Chip8Validator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace chip8 {

void install_core_module(Chip8CoreServices& services) {
  chip8::generated::Chip8::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace chip8
