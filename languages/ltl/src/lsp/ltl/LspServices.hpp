// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ltl/CoreServices.hpp"

namespace ltl {

struct LtlSharedServices : LtlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LtlServices final
    : cursiv::LspServicesFor<LtlCoreServices, LtlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ltl
