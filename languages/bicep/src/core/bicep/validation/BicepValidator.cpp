#include "bicep/validation/BicepValidator.hpp"

#include <memory>

#include "bicep/CoreServices.hpp"

namespace bicep {

void register_validation_checks(BicepCoreServices& services) {
  services.validator = std::make_unique<const BicepValidator>(services);
}

}  // namespace bicep
