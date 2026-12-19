// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "clif/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace clif {

struct ClifSharedServices : ClifSharedCoreServices,
                            cursiv::SharedLspServices {};

struct ClifServices final
    : cursiv::LspServicesFor<ClifCoreServices, ClifSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace clif
