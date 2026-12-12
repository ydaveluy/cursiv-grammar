// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "robotwars/CoreServices.hpp"

namespace robotwars {

struct RobotwarsSharedServices : RobotwarsSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RobotwarsServices final
    : cursiv::LspServicesFor<RobotwarsCoreServices, RobotwarsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace robotwars
