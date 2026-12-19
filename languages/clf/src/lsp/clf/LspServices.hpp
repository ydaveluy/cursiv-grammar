// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "clf/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace clf {

struct ClfSharedServices : ClfSharedCoreServices, cursiv::SharedLspServices {};

struct ClfServices final
    : cursiv::LspServicesFor<ClfCoreServices, ClfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace clf
