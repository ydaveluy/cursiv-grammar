// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "vmf/CoreServices.hpp"

namespace vmf {

struct VmfSharedServices : VmfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VmfServices final
    : cursiv::LspServicesFor<VmfCoreServices, VmfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace vmf
