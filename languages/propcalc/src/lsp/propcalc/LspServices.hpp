// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "propcalc/CoreServices.hpp"

namespace propcalc {

struct PropcalcSharedServices : PropcalcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PropcalcServices final
    : cursiv::LspServicesFor<PropcalcCoreServices, PropcalcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace propcalc
