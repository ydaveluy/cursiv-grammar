// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "miniscript/CoreServices.hpp"

namespace miniscript {

struct MiniscriptSharedServices : MiniscriptSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MiniscriptServices final
    : cursiv::LspServicesFor<MiniscriptCoreServices, MiniscriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace miniscript
