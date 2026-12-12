// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wat/CoreServices.hpp"

namespace wat {

struct WatSharedServices : WatSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WatServices final
    : cursiv::LspServicesFor<WatCoreServices, WatSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wat
