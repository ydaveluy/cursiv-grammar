// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "karel/CoreServices.hpp"

namespace karel {

struct KarelSharedServices : KarelSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct KarelServices final
    : cursiv::LspServicesFor<KarelCoreServices, KarelSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace karel
