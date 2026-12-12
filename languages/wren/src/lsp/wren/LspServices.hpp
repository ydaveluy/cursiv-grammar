// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "wren/CoreServices.hpp"

namespace wren {

struct WrenSharedServices : WrenSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WrenServices final
    : cursiv::LspServicesFor<WrenCoreServices, WrenSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace wren
