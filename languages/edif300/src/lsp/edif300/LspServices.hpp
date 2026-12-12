// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "edif300/CoreServices.hpp"

namespace edif300 {

struct Edif300SharedServices : Edif300SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Edif300Services final
    : cursiv::LspServicesFor<Edif300CoreServices, Edif300SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace edif300
