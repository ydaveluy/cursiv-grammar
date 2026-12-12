// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "dif/CoreServices.hpp"

namespace dif {

struct DifSharedServices : DifSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DifServices final
    : cursiv::LspServicesFor<DifCoreServices, DifSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace dif
