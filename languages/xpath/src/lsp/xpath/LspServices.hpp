// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "xpath/CoreServices.hpp"

namespace xpath {

struct XpathSharedServices : XpathSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct XpathServices final
    : cursiv::LspServicesFor<XpathCoreServices, XpathSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace xpath
