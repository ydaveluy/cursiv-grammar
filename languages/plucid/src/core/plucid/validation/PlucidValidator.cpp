#include "plucid/validation/PlucidValidator.hpp"

#include <memory>

#include "plucid/CoreServices.hpp"

namespace plucid {

void register_validation_checks(PlucidCoreServices& services) {
  services.validator = std::make_unique<const PlucidValidator>(services);
}

}  // namespace plucid
