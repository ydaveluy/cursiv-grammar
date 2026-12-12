// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "focal/CoreServices.hpp"

namespace focal {

struct FocalSharedServices : FocalSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FocalServices final
    : cursiv::LspServicesFor<FocalCoreServices, FocalSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace focal
