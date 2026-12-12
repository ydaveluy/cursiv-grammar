// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "callable/CoreServices.hpp"

namespace callable {

struct CallableSharedServices : CallableSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CallableServices final
    : cursiv::LspServicesFor<CallableCoreServices, CallableSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace callable
