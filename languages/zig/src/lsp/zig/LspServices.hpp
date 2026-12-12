// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "zig/CoreServices.hpp"

namespace zig {

struct ZigSharedServices : ZigSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ZigServices final
    : cursiv::LspServicesFor<ZigCoreServices, ZigSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace zig
