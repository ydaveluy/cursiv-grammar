// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "upnp/CoreServices.hpp"

namespace upnp {

struct UpnpSharedServices : UpnpSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct UpnpServices final
    : cursiv::LspServicesFor<UpnpCoreServices, UpnpSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace upnp
