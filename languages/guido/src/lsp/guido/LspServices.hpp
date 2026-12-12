// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "guido/CoreServices.hpp"

namespace guido {

struct GuidoSharedServices : GuidoSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GuidoServices final
    : cursiv::LspServicesFor<GuidoCoreServices, GuidoSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace guido
