// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "vaxscan/CoreServices.hpp"

namespace vaxscan {

struct VaxscanSharedServices : VaxscanSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VaxscanServices final
    : cursiv::LspServicesFor<VaxscanCoreServices, VaxscanSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace vaxscan
