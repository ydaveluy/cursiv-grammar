// Installs the services of the lisa language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "lisa/CoreServices.hpp"
#include "lisa/generated/Lisa/Module.hpp"
#include "lisa/references/LisaScopeProvider.hpp"
#include "lisa/validation/LisaValidator.hpp"

namespace lisa {

void install_core_module(LisaCoreServices& services) {
  lisa::generated::Lisa::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<LisaScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace lisa
