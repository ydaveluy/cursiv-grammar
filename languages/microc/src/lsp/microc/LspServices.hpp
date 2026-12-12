// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "microc/CoreServices.hpp"

namespace microc {

struct MicrocSharedServices : MicrocSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MicrocServices final
    : cursiv::LspServicesFor<MicrocCoreServices, MicrocSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace microc
