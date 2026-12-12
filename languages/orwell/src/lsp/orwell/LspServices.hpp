// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "orwell/CoreServices.hpp"

namespace orwell {

struct OrwellSharedServices : OrwellSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct OrwellServices final
    : cursiv::LspServicesFor<OrwellCoreServices, OrwellSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace orwell
