// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pf/CoreServices.hpp"

namespace pf {

struct PfSharedServices : PfSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PfServices final
    : cursiv::LspServicesFor<PfCoreServices, PfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pf
