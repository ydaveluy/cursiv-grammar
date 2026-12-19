#include "alef/validation/AlefValidator.hpp"

#include <memory>

#include "alef/CoreServices.hpp"

namespace alef {

void register_validation_checks(AlefCoreServices& services) {
  services.validator = std::make_unique<const AlefValidator>(services);
}

}  // namespace alef
