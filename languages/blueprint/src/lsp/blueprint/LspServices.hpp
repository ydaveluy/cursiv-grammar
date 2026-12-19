// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "blueprint/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace blueprint {

struct BlueprintSharedServices : BlueprintSharedCoreServices,
                                 cursiv::SharedLspServices {};

struct BlueprintServices final
    : cursiv::LspServicesFor<BlueprintCoreServices, BlueprintSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace blueprint
