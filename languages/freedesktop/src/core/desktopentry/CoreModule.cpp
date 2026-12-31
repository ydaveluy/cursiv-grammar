// Installs the services of the desktopentry language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "desktopentry/CoreServices.hpp"
#include "desktopentry/generated/DesktopEntry/Module.hpp"
#include "desktopentry/validation/DesktopEntryValidator.hpp"

namespace desktopentry {

void install_core_module(DesktopEntryCoreServices& services) {
  desktopentry::generated::DesktopEntry::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace desktopentry
