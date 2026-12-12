// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "useragent/CoreServices.hpp"

namespace useragent {

struct UseragentSharedServices : UseragentSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct UseragentServices final
    : cursiv::LspServicesFor<UseragentCoreServices, UseragentSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace useragent
