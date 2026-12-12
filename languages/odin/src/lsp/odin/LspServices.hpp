// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "odin/CoreServices.hpp"

namespace odin {

struct OdinSharedServices : OdinSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct OdinServices final
    : cursiv::LspServicesFor<OdinCoreServices, OdinSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace odin
