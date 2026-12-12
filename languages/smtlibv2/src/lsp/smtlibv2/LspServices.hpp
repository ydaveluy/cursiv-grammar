// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "smtlibv2/CoreServices.hpp"

namespace smtlibv2 {

struct Smtlibv2SharedServices : Smtlibv2SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Smtlibv2Services final
    : cursiv::LspServicesFor<Smtlibv2CoreServices, Smtlibv2SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace smtlibv2
