// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "aspectj/CoreServices.hpp"

namespace aspectj {

struct AspectjSharedServices : AspectjSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AspectjServices final
    : cursiv::LspServicesFor<AspectjCoreServices, AspectjSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace aspectj
