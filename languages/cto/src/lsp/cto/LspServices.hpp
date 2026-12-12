// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cto/CoreServices.hpp"

namespace cto {

struct CtoSharedServices : CtoSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CtoServices final
    : cursiv::LspServicesFor<CtoCoreServices, CtoSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cto
