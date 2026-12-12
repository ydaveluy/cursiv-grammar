// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sici/CoreServices.hpp"

namespace sici {

struct SiciSharedServices : SiciSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SiciServices final
    : cursiv::LspServicesFor<SiciCoreServices, SiciSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sici
