#include "apex/validation/ApexValidator.hpp"

#include <memory>

#include "apex/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace apex {

void register_validation_checks(ApexCoreServices& services) {
  services.validator = std::make_unique<const ApexValidator>(services);
}

}  // namespace apex
