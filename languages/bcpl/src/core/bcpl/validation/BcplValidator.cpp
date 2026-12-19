#include "bcpl/validation/BcplValidator.hpp"

#include <memory>

#include "bcpl/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace bcpl {

void register_validation_checks(BcplCoreServices& services) {
  services.validator = std::make_unique<const BcplValidator>(services);
}

}  // namespace bcpl
