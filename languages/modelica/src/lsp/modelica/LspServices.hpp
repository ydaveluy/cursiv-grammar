// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "modelica/CoreServices.hpp"

namespace modelica {

struct ModelicaSharedServices : ModelicaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ModelicaServices final
    : cursiv::LspServicesFor<ModelicaCoreServices, ModelicaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace modelica
