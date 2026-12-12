// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rcs/CoreServices.hpp"

namespace rcs {

struct RcsSharedServices : RcsSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RcsServices final
    : cursiv::LspServicesFor<RcsCoreServices, RcsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rcs
