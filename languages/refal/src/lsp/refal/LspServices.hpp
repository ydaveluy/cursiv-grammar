// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "refal/CoreServices.hpp"

namespace refal {

struct RefalSharedServices : RefalSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RefalServices final
    : cursiv::LspServicesFor<RefalCoreServices, RefalSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace refal
