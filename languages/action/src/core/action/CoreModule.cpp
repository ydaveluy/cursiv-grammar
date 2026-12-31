// Installs the services of the action language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "action/CoreServices.hpp"
#include "action/generated/Action/Module.hpp"
#include "action/validation/ActionValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace action {

void install_core_module(ActionCoreServices& services) {
  action::generated::Action::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace action
