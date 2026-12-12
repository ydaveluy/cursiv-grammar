// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sysmlv2/CoreServices.hpp"

namespace sysmlv2 {

struct SysmlV2SharedServices : SysmlV2SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SysmlV2Services final
    : cursiv::LspServicesFor<SysmlV2CoreServices, SysmlV2SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sysmlv2
