// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sharc/CoreServices.hpp"

namespace sharc {

struct SharcSharedServices : SharcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SharcServices final
    : cursiv::LspServicesFor<SharcCoreServices, SharcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sharc
