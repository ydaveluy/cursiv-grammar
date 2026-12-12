// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "mps/CoreServices.hpp"

namespace mps {

struct MpsSharedServices : MpsSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MpsServices final
    : cursiv::LspServicesFor<MpsCoreServices, MpsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace mps
