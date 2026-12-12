// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ttm/CoreServices.hpp"

namespace ttm {

struct TtmSharedServices : TtmSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TtmServices final
    : cursiv::LspServicesFor<TtmCoreServices, TtmSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ttm
