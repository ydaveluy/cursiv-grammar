// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "matlab/CoreServices.hpp"

namespace matlab {

struct MatlabSharedServices : MatlabSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MatlabServices final
    : cursiv::LspServicesFor<MatlabCoreServices, MatlabSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace matlab
