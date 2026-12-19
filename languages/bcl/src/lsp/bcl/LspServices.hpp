// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "bcl/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace bcl {

struct BclSharedServices : BclSharedCoreServices, cursiv::SharedLspServices {};

struct BclServices final
    : cursiv::LspServicesFor<BclCoreServices, BclSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bcl
