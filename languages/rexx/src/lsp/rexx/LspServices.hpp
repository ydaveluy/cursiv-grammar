// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rexx/CoreServices.hpp"

namespace rexx {

struct RexxSharedServices : RexxSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RexxServices final
    : cursiv::LspServicesFor<RexxCoreServices, RexxSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rexx
