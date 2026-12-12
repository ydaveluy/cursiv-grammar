// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cmake/CoreServices.hpp"

namespace cmake {

struct CmakeSharedServices : CmakeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CmakeServices final
    : cursiv::LspServicesFor<CmakeCoreServices, CmakeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cmake
