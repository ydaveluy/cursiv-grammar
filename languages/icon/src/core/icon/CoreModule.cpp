// Installs the services of the icon language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "icon/CoreServices.hpp"
#include "icon/generated/Icon/Module.hpp"
#include "icon/validation/IconValidator.hpp"

namespace icon {

void install_core_module(IconCoreServices& services) {
  icon::generated::Icon::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace icon
