// Installs the services of the icalendar language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "icalendar/CoreServices.hpp"
#include "icalendar/generated/Icalendar/Module.hpp"
#include "icalendar/validation/IcalendarValidator.hpp"

namespace icalendar {

void install_core_module(IcalendarCoreServices& services) {
  icalendar::generated::Icalendar::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace icalendar
