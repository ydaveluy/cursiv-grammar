// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cookie/CoreServices.hpp"

namespace cookie {

struct CookieSharedServices : CookieSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CookieServices final
    : cursiv::LspServicesFor<CookieCoreServices, CookieSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cookie
