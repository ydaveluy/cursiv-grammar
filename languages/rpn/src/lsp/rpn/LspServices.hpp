// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rpn/CoreServices.hpp"

namespace rpn {

struct RpnSharedServices : RpnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RpnServices final
    : cursiv::LspServicesFor<RpnCoreServices, RpnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rpn
