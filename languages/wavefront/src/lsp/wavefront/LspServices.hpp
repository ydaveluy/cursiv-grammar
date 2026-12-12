// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wavefront/CoreServices.hpp"

namespace wavefront {

struct WavefrontSharedServices : WavefrontSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WavefrontServices final
    : cursiv::LspServicesFor<WavefrontCoreServices, WavefrontSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wavefront
