// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "apex/CoreServices.hpp"

namespace apex {

struct ApexSharedServices : ApexSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ApexServices final
    : cursiv::LspServicesFor<ApexCoreServices, ApexSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace apex
