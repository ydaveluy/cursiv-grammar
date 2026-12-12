// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "caql/CoreServices.hpp"

namespace caql {

struct CaqlSharedServices : CaqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CaqlServices final
    : cursiv::LspServicesFor<CaqlCoreServices, CaqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace caql
