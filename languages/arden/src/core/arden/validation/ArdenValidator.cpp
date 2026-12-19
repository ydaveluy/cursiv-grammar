#include "arden/validation/ArdenValidator.hpp"

#include <memory>

#include "arden/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace arden {

void register_validation_checks(ArdenCoreServices& services) {
  services.validator = std::make_unique<const ArdenValidator>(services);
}

}  // namespace arden
