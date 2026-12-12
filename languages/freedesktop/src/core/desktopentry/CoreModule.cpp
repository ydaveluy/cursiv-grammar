// Installs the services of the desktopentry language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "desktopentry/CoreServices.hpp"
#include "desktopentry/validation/DesktopEntryValidator.hpp"
#include "desktopentry/generated/DesktopEntry/Module.hpp"

namespace desktopentry {

void install_core_module(DesktopEntryCoreServices& services) {
  desktopentry::generated::DesktopEntry::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace desktopentry
