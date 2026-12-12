// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "dot/CoreServices.hpp"

namespace dot {

struct DotSharedServices : DotSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DotServices final
    : cursiv::LspServicesFor<DotCoreServices, DotSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace dot
