// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "informix/CoreServices.hpp"

namespace informix {

struct InformixSharedServices : InformixSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct InformixServices final
    : cursiv::LspServicesFor<InformixCoreServices, InformixSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace informix
