// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "argus/CoreServices.hpp"

namespace argus {

struct ArgusSharedServices : ArgusSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ArgusServices final
    : cursiv::LspServicesFor<ArgusCoreServices, ArgusSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace argus
