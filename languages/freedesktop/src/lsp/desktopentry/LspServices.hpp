// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "desktopentry/CoreServices.hpp"

namespace desktopentry {

struct DesktopEntrySharedServices : DesktopEntrySharedCoreServices,
                                    cursiv::SharedLspServices {};

struct DesktopEntryServices final
    : cursiv::LspServicesFor<DesktopEntryCoreServices,
                             DesktopEntrySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace desktopentry
