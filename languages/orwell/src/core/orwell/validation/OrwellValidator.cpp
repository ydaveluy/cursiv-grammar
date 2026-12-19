#include "orwell/validation/OrwellValidator.hpp"

#include <memory>

#include "orwell/CoreServices.hpp"

namespace orwell {

void register_validation_checks(OrwellCoreServices& services) {
  services.validator = std::make_unique<const OrwellValidator>(services);
}

}  // namespace orwell
