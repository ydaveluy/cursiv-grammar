// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "r/CoreServices.hpp"

namespace r {

struct RSharedServices : RSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RServices final
    : cursiv::LspServicesFor<RCoreServices, RSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace r
