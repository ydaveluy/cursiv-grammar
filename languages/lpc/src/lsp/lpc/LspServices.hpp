// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lpc/CoreServices.hpp"

namespace lpc {

struct LpcSharedServices : LpcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LpcServices final
    : cursiv::LspServicesFor<LpcCoreServices, LpcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lpc
