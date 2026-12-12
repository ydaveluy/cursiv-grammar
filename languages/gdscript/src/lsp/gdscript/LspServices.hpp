// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gdscript/CoreServices.hpp"

namespace gdscript {

struct GdscriptSharedServices : GdscriptSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GdscriptServices final
    : cursiv::LspServicesFor<GdscriptCoreServices, GdscriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gdscript
