// Installs the services of the icalendar language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "icalendar/CoreServices.hpp"
#include "icalendar/generated/Icalendar/Module.hpp"
#include "icalendar/validation/IcalendarValidator.hpp"

namespace icalendar {

void install_core_module(IcalendarCoreServices& services) {
  icalendar::generated::Icalendar::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace icalendar
