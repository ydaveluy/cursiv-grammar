// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ron/CoreServices.hpp"

namespace ron {

struct RonSharedServices : RonSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RonServices final
    : cursiv::LspServicesFor<RonCoreServices, RonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ron
