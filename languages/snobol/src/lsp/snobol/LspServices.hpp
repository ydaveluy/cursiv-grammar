// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "snobol/CoreServices.hpp"

namespace snobol {

struct SnobolSharedServices : SnobolSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SnobolServices final
    : cursiv::LspServicesFor<SnobolCoreServices, SnobolSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace snobol
