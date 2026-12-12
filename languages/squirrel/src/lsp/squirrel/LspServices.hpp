// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "squirrel/CoreServices.hpp"

namespace squirrel {

struct SquirrelSharedServices : SquirrelSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SquirrelServices final
    : cursiv::LspServicesFor<SquirrelCoreServices, SquirrelSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace squirrel
