// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cayenne/CoreServices.hpp"

namespace cayenne {

struct CayenneSharedServices : CayenneSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CayenneServices final
    : cursiv::LspServicesFor<CayenneCoreServices, CayenneSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cayenne
