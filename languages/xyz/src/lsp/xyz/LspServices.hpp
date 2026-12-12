// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "xyz/CoreServices.hpp"

namespace xyz {

struct XyzSharedServices : XyzSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct XyzServices final
    : cursiv::LspServicesFor<XyzCoreServices, XyzSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace xyz
