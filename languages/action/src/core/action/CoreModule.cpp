// Installs the services of the action language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "action/CoreServices.hpp"
#include "action/generated/Action/Module.hpp"
#include "action/validation/ActionValidator.hpp"

namespace action {

void install_core_module(ActionCoreServices& services) {
  action::generated::Action::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace action
