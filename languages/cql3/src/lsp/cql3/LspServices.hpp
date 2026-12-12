// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cql3/CoreServices.hpp"

namespace cql3 {

struct Cql3SharedServices : Cql3SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Cql3Services final
    : cursiv::LspServicesFor<Cql3CoreServices, Cql3SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cql3
