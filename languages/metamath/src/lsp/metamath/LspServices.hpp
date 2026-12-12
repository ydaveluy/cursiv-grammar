// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "metamath/CoreServices.hpp"

namespace metamath {

struct MetamathSharedServices : MetamathSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MetamathServices final
    : cursiv::LspServicesFor<MetamathCoreServices, MetamathSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace metamath
