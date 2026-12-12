// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "kquery/CoreServices.hpp"

namespace kquery {

struct KquerySharedServices : KquerySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct KqueryServices final
    : cursiv::LspServicesFor<KqueryCoreServices, KquerySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace kquery
