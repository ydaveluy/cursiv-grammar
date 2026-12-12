// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "istc/CoreServices.hpp"

namespace istc {

struct IstcSharedServices : IstcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct IstcServices final
    : cursiv::LspServicesFor<IstcCoreServices, IstcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace istc
