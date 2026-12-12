// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pcre/CoreServices.hpp"

namespace pcre {

struct PcreSharedServices : PcreSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PcreServices final
    : cursiv::LspServicesFor<PcreCoreServices, PcreSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pcre
