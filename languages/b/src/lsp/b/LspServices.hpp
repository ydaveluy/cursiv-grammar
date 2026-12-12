// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "b/CoreServices.hpp"

namespace b {

struct BSharedServices : BSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BServices final
    : cursiv::LspServicesFor<BCoreServices, BSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace b
