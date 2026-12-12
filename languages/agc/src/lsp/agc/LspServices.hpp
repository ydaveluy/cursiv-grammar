// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "agc/CoreServices.hpp"

namespace agc {

struct AgcSharedServices : AgcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AgcServices final
    : cursiv::LspServicesFor<AgcCoreServices, AgcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace agc
