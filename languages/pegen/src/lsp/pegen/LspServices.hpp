// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pegen/CoreServices.hpp"

namespace pegen {

struct PegenSharedServices : PegenSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PegenServices final
    : cursiv::LspServicesFor<PegenCoreServices, PegenSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pegen
