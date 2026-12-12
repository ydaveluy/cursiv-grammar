// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "p/CoreServices.hpp"

namespace p {

struct PSharedServices : PSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PServices final
    : cursiv::LspServicesFor<PCoreServices, PSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace p
