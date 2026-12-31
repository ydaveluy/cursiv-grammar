// Installs the services of the scotty language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "scotty/CoreServices.hpp"
#include "scotty/generated/Scotty/Module.hpp"
#include "scotty/references/ScottyScopeProvider.hpp"
#include "scotty/validation/ScottyValidator.hpp"

namespace scotty {

void install_core_module(ScottyCoreServices& services) {
  scotty::generated::Scotty::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<ScottyScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace scotty
