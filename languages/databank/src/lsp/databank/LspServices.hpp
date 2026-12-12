// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "databank/CoreServices.hpp"

namespace databank {

struct DatabankSharedServices : DatabankSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DatabankServices final
    : cursiv::LspServicesFor<DatabankCoreServices, DatabankSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace databank
