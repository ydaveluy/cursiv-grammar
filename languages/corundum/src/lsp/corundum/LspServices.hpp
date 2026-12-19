// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "corundum/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace corundum {

struct CorundumSharedServices : CorundumSharedCoreServices,
                                cursiv::SharedLspServices {};

struct CorundumServices final
    : cursiv::LspServicesFor<CorundumCoreServices, CorundumSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace corundum
