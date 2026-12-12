// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "yini/CoreServices.hpp"

namespace yini {

struct YiniSharedServices : YiniSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct YiniServices final
    : cursiv::LspServicesFor<YiniCoreServices, YiniSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace yini
