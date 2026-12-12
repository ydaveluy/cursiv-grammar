// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "icalendar/CoreServices.hpp"

namespace icalendar {

struct IcalendarSharedServices : IcalendarSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct IcalendarServices final
    : cursiv::LspServicesFor<IcalendarCoreServices, IcalendarSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace icalendar
