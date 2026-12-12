// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "szf/CoreServices.hpp"

namespace szf {

struct SzfSharedServices : SzfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SzfServices final
    : cursiv::LspServicesFor<SzfCoreServices, SzfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace szf
