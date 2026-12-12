// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rfc822/CoreServices.hpp"

namespace rfc822 {

struct Rfc822SharedServices : Rfc822SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Rfc822Services final
    : cursiv::LspServicesFor<Rfc822CoreServices, Rfc822SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rfc822
