// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "acme/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace acme {

struct AcmeSharedServices : AcmeSharedCoreServices,
                            cursiv::SharedLspServices {};

struct AcmeServices final
    : cursiv::LspServicesFor<AcmeCoreServices, AcmeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace acme
