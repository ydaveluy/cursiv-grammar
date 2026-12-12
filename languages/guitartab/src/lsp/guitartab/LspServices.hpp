// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "guitartab/CoreServices.hpp"

namespace guitartab {

struct GuitartabSharedServices : GuitartabSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GuitartabServices final
    : cursiv::LspServicesFor<GuitartabCoreServices, GuitartabSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace guitartab
