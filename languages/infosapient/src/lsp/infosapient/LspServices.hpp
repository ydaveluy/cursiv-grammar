// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "infosapient/CoreServices.hpp"

namespace infosapient {

struct InfosapientSharedServices : InfosapientSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct InfosapientServices final
    : cursiv::LspServicesFor<InfosapientCoreServices,
                             InfosapientSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace infosapient
