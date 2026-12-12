// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "algol60/CoreServices.hpp"

namespace algol60 {

struct Algol60SharedServices : Algol60SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Algol60Services final
    : cursiv::LspServicesFor<Algol60CoreServices, Algol60SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace algol60
