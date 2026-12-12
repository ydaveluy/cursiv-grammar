// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pbm/CoreServices.hpp"

namespace pbm {

struct PbmSharedServices : PbmSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PbmServices final
    : cursiv::LspServicesFor<PbmCoreServices, PbmSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pbm
