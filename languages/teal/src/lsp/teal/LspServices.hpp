// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "teal/CoreServices.hpp"

namespace teal {

struct TealSharedServices : TealSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TealServices final
    : cursiv::LspServicesFor<TealCoreServices, TealSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace teal
