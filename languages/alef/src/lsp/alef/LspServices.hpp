// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "alef/CoreServices.hpp"

namespace alef {

struct AlefSharedServices : AlefSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AlefServices final
    : cursiv::LspServicesFor<AlefCoreServices, AlefSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace alef
