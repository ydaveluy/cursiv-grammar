// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "trapc/CoreServices.hpp"

namespace trapc {

struct TrapcSharedServices : TrapcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TrapcServices final
    : cursiv::LspServicesFor<TrapcCoreServices, TrapcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace trapc
