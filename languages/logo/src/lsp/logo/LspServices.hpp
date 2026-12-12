// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "logo/CoreServices.hpp"

namespace logo {

struct LogoSharedServices : LogoSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LogoServices final
    : cursiv::LspServicesFor<LogoCoreServices, LogoSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace logo
