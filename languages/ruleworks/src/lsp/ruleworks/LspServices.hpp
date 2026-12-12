// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ruleworks/CoreServices.hpp"

namespace ruleworks {

struct RuleworksSharedServices : RuleworksSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RuleworksServices final
    : cursiv::LspServicesFor<RuleworksCoreServices, RuleworksSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ruleworks
