// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ply/CoreServices.hpp"

namespace ply {

struct PlySharedServices : PlySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PlyServices final
    : cursiv::LspServicesFor<PlyCoreServices, PlySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ply
