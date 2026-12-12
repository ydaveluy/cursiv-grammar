// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "edn/CoreServices.hpp"

namespace edn {

struct EdnSharedServices : EdnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct EdnServices final
    : cursiv::LspServicesFor<EdnCoreServices, EdnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace edn
