// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "oberon/CoreServices.hpp"

namespace oberon {

struct OberonSharedServices : OberonSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct OberonServices final
    : cursiv::LspServicesFor<OberonCoreServices, OberonSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace oberon
