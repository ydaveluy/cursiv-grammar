// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tnsnames/CoreServices.hpp"

namespace tnsnames {

struct TnsnamesSharedServices : TnsnamesSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TnsnamesServices final
    : cursiv::LspServicesFor<TnsnamesCoreServices, TnsnamesSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tnsnames
