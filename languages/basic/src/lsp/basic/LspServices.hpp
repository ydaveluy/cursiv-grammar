// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "basic/CoreServices.hpp"

namespace basic {

struct BasicSharedServices : BasicSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BasicServices final
    : cursiv::LspServicesFor<BasicCoreServices, BasicSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace basic
