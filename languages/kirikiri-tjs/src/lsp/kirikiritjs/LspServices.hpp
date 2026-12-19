// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "kirikiritjs/CoreServices.hpp"

namespace kirikiritjs {

struct KirikiriTjsSharedServices : KirikiriTjsSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct KirikiriTjsServices final
    : cursiv::LspServicesFor<KirikiriTjsCoreServices,
                             KirikiriTjsSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace kirikiritjs
