#include "focal/validation/FocalValidator.hpp"

#include <memory>

#include "focal/CoreServices.hpp"

namespace focal {

void register_validation_checks(FocalCoreServices& services) {
  services.validator = std::make_unique<const FocalValidator>(services);
}

}  // namespace focal
