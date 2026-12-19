#include "chip8/validation/Chip8Validator.hpp"

#include <memory>

#include "chip8/CoreServices.hpp"

namespace chip8 {

void register_validation_checks(Chip8CoreServices& services) {
  services.validator = std::make_unique<const Chip8Validator>(services);
}

}  // namespace chip8
