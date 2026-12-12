// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pdn/CoreServices.hpp"

namespace pdn {

struct PdnSharedServices : PdnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PdnServices final
    : cursiv::LspServicesFor<PdnCoreServices, PdnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pdn
