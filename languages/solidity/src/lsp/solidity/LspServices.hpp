// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "solidity/CoreServices.hpp"

namespace solidity {

struct SoliditySharedServices : SoliditySharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SolidityServices final
    : cursiv::LspServicesFor<SolidityCoreServices, SoliditySharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace solidity
