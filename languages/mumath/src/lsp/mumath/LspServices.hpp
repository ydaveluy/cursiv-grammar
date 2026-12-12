// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "mumath/CoreServices.hpp"

namespace mumath {

struct MumathSharedServices : MumathSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MumathServices final
    : cursiv::LspServicesFor<MumathCoreServices, MumathSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace mumath
