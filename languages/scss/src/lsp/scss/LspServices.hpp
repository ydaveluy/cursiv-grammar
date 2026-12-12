// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "scss/CoreServices.hpp"

namespace scss {

struct ScssSharedServices : ScssSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ScssServices final
    : cursiv::LspServicesFor<ScssCoreServices, ScssSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace scss
