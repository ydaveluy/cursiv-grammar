// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wkt/CoreServices.hpp"

namespace wkt {

struct WktSharedServices : WktSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WktServices final
    : cursiv::LspServicesFor<WktCoreServices, WktSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wkt
