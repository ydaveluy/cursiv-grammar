// Installs the services of the icon language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "icon/CoreServices.hpp"
#include "icon/validation/IconValidator.hpp"
#include "icon/generated/Icon/Module.hpp"

namespace icon {

void install_core_module(IconCoreServices& services) {
  icon::generated::Icon::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace icon
