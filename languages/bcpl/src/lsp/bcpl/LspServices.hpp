// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bcpl/CoreServices.hpp"

namespace bcpl {

struct BcplSharedServices : BcplSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BcplServices final
    : cursiv::LspServicesFor<BcplCoreServices, BcplSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bcpl
