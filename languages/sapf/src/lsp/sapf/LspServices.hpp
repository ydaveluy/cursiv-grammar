// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sapf/CoreServices.hpp"

namespace sapf {

struct SapfSharedServices : SapfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SapfServices final
    : cursiv::LspServicesFor<SapfCoreServices, SapfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sapf
