// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "creole/CoreServices.hpp"

namespace creole {

struct CreoleSharedServices : CreoleSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CreoleServices final
    : cursiv::LspServicesFor<CreoleCoreServices, CreoleSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace creole
