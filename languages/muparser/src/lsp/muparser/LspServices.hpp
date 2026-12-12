// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "muparser/CoreServices.hpp"

namespace muparser {

struct MuparserSharedServices : MuparserSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MuparserServices final
    : cursiv::LspServicesFor<MuparserCoreServices, MuparserSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace muparser
