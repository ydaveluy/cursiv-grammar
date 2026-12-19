#include "parkingsign/validation/ParkingsignValidator.hpp"

#include <memory>

#include "parkingsign/CoreServices.hpp"

namespace parkingsign {

void register_validation_checks(ParkingsignCoreServices& services) {
  services.validator = std::make_unique<const ParkingsignValidator>(services);
}

}  // namespace parkingsign
