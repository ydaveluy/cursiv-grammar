#include "dart2/validation/Dart2Validator.hpp"

#include <memory>

#include "dart2/CoreServices.hpp"

namespace dart2 {

void register_validation_checks(Dart2CoreServices& services) {
  services.validator = std::make_unique<const Dart2Validator>(services);
}

}  // namespace dart2
