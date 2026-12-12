// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "vba/CoreServices.hpp"

namespace vba {

struct VbaSharedServices : VbaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VbaServices final
    : cursiv::LspServicesFor<VbaCoreServices, VbaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace vba
