// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ctl/CoreServices.hpp"

namespace ctl {

struct CtlSharedServices : CtlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CtlServices final
    : cursiv::LspServicesFor<CtlCoreServices, CtlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ctl
