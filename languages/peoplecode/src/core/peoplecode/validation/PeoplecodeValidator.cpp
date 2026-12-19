#include "peoplecode/validation/PeoplecodeValidator.hpp"

#include <memory>

#include "peoplecode/CoreServices.hpp"

namespace peoplecode {

void register_validation_checks(PeoplecodeCoreServices& services) {
  services.validator = std::make_unique<const PeoplecodeValidator>(services);
}

}  // namespace peoplecode
