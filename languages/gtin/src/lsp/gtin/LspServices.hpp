// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gtin/CoreServices.hpp"

namespace gtin {

struct GtinSharedServices : GtinSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GtinServices final
    : cursiv::LspServicesFor<GtinCoreServices, GtinSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gtin
