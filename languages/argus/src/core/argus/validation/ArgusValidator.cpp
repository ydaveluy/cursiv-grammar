#include "argus/validation/ArgusValidator.hpp"

#include <memory>

#include "argus/CoreServices.hpp"

namespace argus {

void register_validation_checks(ArgusCoreServices& services) {
  services.validator = std::make_unique<const ArgusValidator>(services);
}

}  // namespace argus
