// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lrc/CoreServices.hpp"

namespace lrc {

struct LrcSharedServices : LrcSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LrcServices final
    : cursiv::LspServicesFor<LrcCoreServices, LrcSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lrc
