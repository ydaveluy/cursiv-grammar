// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bicep/CoreServices.hpp"

namespace bicep {

struct BicepSharedServices : BicepSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BicepServices final
    : cursiv::LspServicesFor<BicepCoreServices, BicepSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bicep
