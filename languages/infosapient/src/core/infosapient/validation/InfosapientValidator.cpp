#include "infosapient/validation/InfosapientValidator.hpp"

#include <memory>

#include "infosapient/CoreServices.hpp"

namespace infosapient {

void register_validation_checks(InfosapientCoreServices& services) {
  services.validator = std::make_unique<const InfosapientValidator>(services);
}

}  // namespace infosapient
