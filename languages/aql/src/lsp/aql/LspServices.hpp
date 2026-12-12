// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "aql/CoreServices.hpp"

namespace aql {

struct AqlSharedServices : AqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AqlServices final
    : cursiv::LspServicesFor<AqlCoreServices, AqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace aql
