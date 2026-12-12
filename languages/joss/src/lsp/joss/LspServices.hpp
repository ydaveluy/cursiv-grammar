// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "joss/CoreServices.hpp"

namespace joss {

struct JossSharedServices : JossSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JossServices final
    : cursiv::LspServicesFor<JossCoreServices, JossSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace joss
