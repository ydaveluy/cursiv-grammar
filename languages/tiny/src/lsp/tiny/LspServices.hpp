// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tiny/CoreServices.hpp"

namespace tiny {

struct TinySharedServices : TinySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TinyServices final
    : cursiv::LspServicesFor<TinyCoreServices, TinySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tiny
