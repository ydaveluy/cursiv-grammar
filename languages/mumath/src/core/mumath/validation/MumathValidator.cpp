#include "mumath/validation/MumathValidator.hpp"

#include <memory>

#include "mumath/CoreServices.hpp"

namespace mumath {

void register_validation_checks(MumathCoreServices& services) {
  services.validator = std::make_unique<const MumathValidator>(services);
}

}  // namespace mumath
