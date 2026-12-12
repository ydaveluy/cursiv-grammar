// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sieve/CoreServices.hpp"

namespace sieve {

struct SieveSharedServices : SieveSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SieveServices final
    : cursiv::LspServicesFor<SieveCoreServices, SieveSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sieve
