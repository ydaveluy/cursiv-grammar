// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pike/CoreServices.hpp"

namespace pike {

struct PikeSharedServices : PikeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PikeServices final
    : cursiv::LspServicesFor<PikeCoreServices, PikeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pike
