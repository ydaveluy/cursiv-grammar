#include "caql/validation/CaqlValidator.hpp"

#include <memory>

#include "caql/CoreServices.hpp"

namespace caql {

void register_validation_checks(CaqlCoreServices& services) {
  services.validator = std::make_unique<const CaqlValidator>(services);
}

}  // namespace caql
