// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "mumps/CoreServices.hpp"

namespace mumps {

struct MumpsSharedServices : MumpsSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MumpsServices final
    : cursiv::LspServicesFor<MumpsCoreServices, MumpsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace mumps
