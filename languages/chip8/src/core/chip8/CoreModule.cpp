// Installs the services of the chip8 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "chip8/CoreServices.hpp"
#include "chip8/generated/Chip8/Module.hpp"
#include "chip8/validation/Chip8Validator.hpp"

namespace chip8 {

void install_core_module(Chip8CoreServices& services) {
  chip8::generated::Chip8::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace chip8
