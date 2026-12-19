// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "aql/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace aql {

struct AqlSharedServices : AqlSharedCoreServices, cursiv::SharedLspServices {};

struct AqlServices final
    : cursiv::LspServicesFor<AqlCoreServices, AqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace aql
