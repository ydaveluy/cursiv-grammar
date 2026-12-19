#include "spl/validation/SplValidator.hpp"

#include <memory>

#include "spl/CoreServices.hpp"

namespace spl {

void register_validation_checks(SplCoreServices& services) {
  services.validator = std::make_unique<const SplValidator>(services);
}

}  // namespace spl
