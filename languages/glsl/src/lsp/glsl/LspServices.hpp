// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "glsl/CoreServices.hpp"

namespace glsl {

struct GlslSharedServices : GlslSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GlslServices final
    : cursiv::LspServicesFor<GlslCoreServices, GlslSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace glsl
