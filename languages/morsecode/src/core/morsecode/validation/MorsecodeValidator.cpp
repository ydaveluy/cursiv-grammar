#include "morsecode/validation/MorsecodeValidator.hpp"

#include <memory>

#include "morsecode/CoreServices.hpp"

namespace morsecode {

void register_validation_checks(MorsecodeCoreServices& services) {
  services.validator = std::make_unique<const MorsecodeValidator>(services);
}

}  // namespace morsecode
