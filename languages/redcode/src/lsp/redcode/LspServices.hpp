// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "redcode/CoreServices.hpp"

namespace redcode {

struct RedcodeSharedServices : RedcodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RedcodeServices final
    : cursiv::LspServicesFor<RedcodeCoreServices, RedcodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace redcode
