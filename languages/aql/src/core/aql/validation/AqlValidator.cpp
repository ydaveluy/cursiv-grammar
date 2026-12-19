#include "aql/validation/AqlValidator.hpp"

#include <memory>

#include "aql/CoreServices.hpp"

namespace aql {

void register_validation_checks(AqlCoreServices& services) {
  services.validator = std::make_unique<const AqlValidator>(services);
}

}  // namespace aql
