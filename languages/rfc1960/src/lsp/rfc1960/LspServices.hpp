// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rfc1960/CoreServices.hpp"

namespace rfc1960 {

struct Rfc1960SharedServices : Rfc1960SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Rfc1960Services final
    : cursiv::LspServicesFor<Rfc1960CoreServices, Rfc1960SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rfc1960
