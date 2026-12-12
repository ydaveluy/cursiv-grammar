// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lcc/CoreServices.hpp"

namespace lcc {

struct LccSharedServices : LccSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LccServices final
    : cursiv::LspServicesFor<LccCoreServices, LccSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lcc
