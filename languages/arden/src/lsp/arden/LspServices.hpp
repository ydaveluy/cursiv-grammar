// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "arden/CoreServices.hpp"

namespace arden {

struct ArdenSharedServices : ArdenSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ArdenServices final
    : cursiv::LspServicesFor<ArdenCoreServices, ArdenSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace arden
