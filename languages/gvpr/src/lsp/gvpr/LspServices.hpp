// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gvpr/CoreServices.hpp"

namespace gvpr {

struct GvprSharedServices : GvprSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GvprServices final
    : cursiv::LspServicesFor<GvprCoreServices, GvprSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gvpr
