// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "velocity/CoreServices.hpp"

namespace velocity {

struct VelocitySharedServices : VelocitySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VelocityServices final
    : cursiv::LspServicesFor<VelocityCoreServices, VelocitySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace velocity
