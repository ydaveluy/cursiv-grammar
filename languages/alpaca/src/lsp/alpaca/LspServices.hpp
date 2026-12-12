// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "alpaca/CoreServices.hpp"

namespace alpaca {

struct AlpacaSharedServices : AlpacaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AlpacaServices final
    : cursiv::LspServicesFor<AlpacaCoreServices, AlpacaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace alpaca
