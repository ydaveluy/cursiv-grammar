// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "iri/CoreServices.hpp"

namespace iri {

struct IriSharedServices : IriSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct IriServices final
    : cursiv::LspServicesFor<IriCoreServices, IriSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace iri
