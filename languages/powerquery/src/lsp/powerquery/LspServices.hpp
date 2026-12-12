// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "powerquery/CoreServices.hpp"

namespace powerquery {

struct PowerquerySharedServices : PowerquerySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PowerqueryServices final
    : cursiv::LspServicesFor<PowerqueryCoreServices, PowerquerySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace powerquery
