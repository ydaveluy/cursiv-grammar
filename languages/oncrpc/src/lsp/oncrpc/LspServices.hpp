// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "oncrpc/CoreServices.hpp"

namespace oncrpc {

struct OncrpcSharedServices : OncrpcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct OncrpcServices final
    : cursiv::LspServicesFor<OncrpcCoreServices, OncrpcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace oncrpc
