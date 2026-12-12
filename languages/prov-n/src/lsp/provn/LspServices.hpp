// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "provn/CoreServices.hpp"

namespace provn {

struct ProvNSharedServices : ProvNSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ProvNServices final
    : cursiv::LspServicesFor<ProvNCoreServices, ProvNSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace provn
