// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "star/CoreServices.hpp"

namespace star {

struct StarSharedServices : StarSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct StarServices final
    : cursiv::LspServicesFor<StarCoreServices, StarSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace star
