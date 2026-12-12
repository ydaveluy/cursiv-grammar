// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "icon/CoreServices.hpp"

namespace icon {

struct IconSharedServices : IconSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct IconServices final
    : cursiv::LspServicesFor<IconCoreServices, IconSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace icon
