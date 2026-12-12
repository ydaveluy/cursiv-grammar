// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tinymud/CoreServices.hpp"

namespace tinymud {

struct TinymudSharedServices : TinymudSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TinymudServices final
    : cursiv::LspServicesFor<TinymudCoreServices, TinymudSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tinymud
