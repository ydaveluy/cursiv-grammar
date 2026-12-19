// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "basic/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace basic {

struct BasicSharedServices : BasicSharedCoreServices,
                             cursiv::SharedLspServices {};

struct BasicServices final
    : cursiv::LspServicesFor<BasicCoreServices, BasicSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace basic
