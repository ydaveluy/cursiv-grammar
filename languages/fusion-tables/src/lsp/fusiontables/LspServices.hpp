// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fusiontables/CoreServices.hpp"

namespace fusiontables {

struct FusionTablesSharedServices : FusionTablesSharedCoreServices,
                                    cursiv::SharedLspServices {};

struct FusionTablesServices final
    : cursiv::LspServicesFor<FusionTablesCoreServices,
                             FusionTablesSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fusiontables
