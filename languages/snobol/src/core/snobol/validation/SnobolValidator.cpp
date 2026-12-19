#include "snobol/validation/SnobolValidator.hpp"

#include <memory>

#include "snobol/CoreServices.hpp"

namespace snobol {

// No checks yet: nothing here needs validation beyond parsing.
void register_validation_checks(SnobolCoreServices& services) {
  services.validator = std::make_unique<const SnobolValidator>(services);
}

}  // namespace snobol
