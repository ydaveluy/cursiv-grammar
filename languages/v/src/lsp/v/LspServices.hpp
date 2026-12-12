// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "v/CoreServices.hpp"

namespace v {

struct VSharedServices : VSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct VServices final
    : cursiv::LspServicesFor<VCoreServices, VSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace v
