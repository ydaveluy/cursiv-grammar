// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "hexpat/CoreServices.hpp"

namespace hexpat {

struct HexpatSharedServices : HexpatSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct HexpatServices final
    : cursiv::LspServicesFor<HexpatCoreServices, HexpatSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace hexpat
