// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "apt/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace apt {

struct AptSharedServices : AptSharedCoreServices, cursiv::SharedLspServices {};

struct AptServices final
    : cursiv::LspServicesFor<AptCoreServices, AptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace apt
