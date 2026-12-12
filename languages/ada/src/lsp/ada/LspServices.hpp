// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ada/CoreServices.hpp"

namespace ada {

struct AdaSharedServices : AdaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AdaServices final
    : cursiv::LspServicesFor<AdaCoreServices, AdaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ada
