// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tnt/CoreServices.hpp"

namespace tnt {

struct TntSharedServices : TntSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TntServices final
    : cursiv::LspServicesFor<TntCoreServices, TntSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tnt
