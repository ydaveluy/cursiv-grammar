#include "agc/validation/AgcValidator.hpp"

#include <memory>

#include "agc/CoreServices.hpp"
#include "cursiv/validation/ValidationRegistry.hpp"

namespace agc {

void register_validation_checks(AgcCoreServices& services) {
  services.validator = std::make_unique<const AgcValidator>(services);
}

}  // namespace agc
