// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "powerbuilder/CoreServices.hpp"

namespace powerbuilder {

struct PowerbuilderSharedServices : PowerbuilderSharedCoreServices,
                                    cursiv::SharedLspServices {};

struct PowerbuilderServices final
    : cursiv::LspServicesFor<PowerbuilderCoreServices,
                             PowerbuilderSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace powerbuilder
