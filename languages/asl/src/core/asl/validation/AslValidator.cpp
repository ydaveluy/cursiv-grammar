#include "asl/validation/AslValidator.hpp"

#include <memory>

#include "asl/CoreServices.hpp"

namespace asl {

// Nothing here yet: nothing beyond parsing needs a check.
void register_validation_checks(AslCoreServices& services) {
  services.validator = std::make_unique<const AslValidator>(services);
}

}  // namespace asl
