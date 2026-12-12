// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pascal/CoreServices.hpp"

namespace pascal {

struct PascalSharedServices : PascalSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PascalServices final
    : cursiv::LspServicesFor<PascalCoreServices, PascalSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pascal
