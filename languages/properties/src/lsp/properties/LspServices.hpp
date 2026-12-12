// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "properties/CoreServices.hpp"

namespace properties {

struct PropertiesSharedServices : PropertiesSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PropertiesServices final
    : cursiv::LspServicesFor<PropertiesCoreServices, PropertiesSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace properties
