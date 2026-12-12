// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "jam/CoreServices.hpp"

namespace jam {

struct JamSharedServices : JamSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JamServices final
    : cursiv::LspServicesFor<JamCoreServices, JamSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace jam
