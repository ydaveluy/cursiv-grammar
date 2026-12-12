// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "turtledoc/CoreServices.hpp"

namespace turtledoc {

struct TurtleDocSharedServices : TurtleDocSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TurtleDocServices final
    : cursiv::LspServicesFor<TurtleDocCoreServices, TurtleDocSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace turtledoc
