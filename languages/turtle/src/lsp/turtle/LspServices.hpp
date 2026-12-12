// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "turtle/CoreServices.hpp"

namespace turtle {

struct TurtleSharedServices : TurtleSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TurtleServices final
    : cursiv::LspServicesFor<TurtleCoreServices, TurtleSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace turtle
