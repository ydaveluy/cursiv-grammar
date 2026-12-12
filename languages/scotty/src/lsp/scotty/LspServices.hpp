// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "scotty/CoreServices.hpp"

namespace scotty {

struct ScottySharedServices : ScottySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ScottyServices final
    : cursiv::LspServicesFor<ScottyCoreServices, ScottySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace scotty
