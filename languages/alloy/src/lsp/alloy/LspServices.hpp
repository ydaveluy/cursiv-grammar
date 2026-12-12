// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "alloy/CoreServices.hpp"

namespace alloy {

struct AlloySharedServices : AlloySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AlloyServices final
    : cursiv::LspServicesFor<AlloyCoreServices, AlloySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace alloy
