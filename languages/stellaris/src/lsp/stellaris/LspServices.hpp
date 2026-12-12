// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "stellaris/CoreServices.hpp"

namespace stellaris {

struct StellarisSharedServices : StellarisSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct StellarisServices final
    : cursiv::LspServicesFor<StellarisCoreServices, StellarisSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace stellaris
