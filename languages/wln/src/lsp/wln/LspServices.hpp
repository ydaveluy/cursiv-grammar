// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wln/CoreServices.hpp"

namespace wln {

struct WlnSharedServices : WlnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WlnServices final
    : cursiv::LspServicesFor<WlnCoreServices, WlnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wln
