// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pmmn/CoreServices.hpp"

namespace pmmn {

struct PmmnSharedServices : PmmnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PmmnServices final
    : cursiv::LspServicesFor<PmmnCoreServices, PmmnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pmmn
