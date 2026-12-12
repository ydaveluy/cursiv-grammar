// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "plantuml/CoreServices.hpp"

namespace plantuml {

struct PlantUMLSharedServices : PlantUMLSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PlantUMLServices final
    : cursiv::LspServicesFor<PlantUMLCoreServices, PlantUMLSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace plantuml
