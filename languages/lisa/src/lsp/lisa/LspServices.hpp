// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lisa/CoreServices.hpp"

namespace lisa {

struct LisaSharedServices : LisaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LisaServices final
    : cursiv::LspServicesFor<LisaCoreServices, LisaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lisa
