#include "velocity/validation/VelocityValidator.hpp"

#include <memory>

#include "velocity/CoreServices.hpp"

namespace velocity {

void register_validation_checks(VelocityCoreServices& services) {
  services.validator = std::make_unique<const VelocityValidator>(services);
}

}  // namespace velocity
