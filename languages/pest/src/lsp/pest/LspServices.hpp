// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pest/CoreServices.hpp"

namespace pest {

struct PestSharedServices : PestSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PestServices final
    : cursiv::LspServicesFor<PestCoreServices, PestSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pest
