#include "creole/validation/CreoleValidator.hpp"

#include <memory>

#include "creole/CoreServices.hpp"

namespace creole {

// No check registered: nothing here.
void register_validation_checks(CreoleCoreServices& services) {
  services.validator = std::make_unique<const CreoleValidator>(services);
}

}  // namespace creole
