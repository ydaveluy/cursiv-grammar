// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ocl/CoreServices.hpp"

namespace ocl {

struct OclSharedServices : OclSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct OclServices final
    : cursiv::LspServicesFor<OclCoreServices, OclSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ocl
