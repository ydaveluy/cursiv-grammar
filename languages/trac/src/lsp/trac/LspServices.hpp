// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "trac/CoreServices.hpp"

namespace trac {

struct TracSharedServices : TracSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TracServices final
    : cursiv::LspServicesFor<TracCoreServices, TracSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace trac
