// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "corundum/CoreServices.hpp"

namespace corundum {

struct CorundumSharedServices : CorundumSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CorundumServices final
    : cursiv::LspServicesFor<CorundumCoreServices, CorundumSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace corundum
