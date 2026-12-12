// Installs the services of the scotty language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "scotty/CoreServices.hpp"
#include "scotty/validation/ScottyValidator.hpp"
#include "scotty/generated/Scotty/Module.hpp"

namespace scotty {

void install_core_module(ScottyCoreServices& services) {
  scotty::generated::Scotty::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace scotty
