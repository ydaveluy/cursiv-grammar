#include "vaxscan/validation/VaxscanValidator.hpp"

#include <memory>

#include "vaxscan/CoreServices.hpp"

namespace vaxscan {

// None yet: nothing here needs a check beyond parsing.
void register_validation_checks(VaxscanCoreServices& services) {
  services.validator = std::make_unique<const VaxscanValidator>(services);
}

}  // namespace vaxscan
