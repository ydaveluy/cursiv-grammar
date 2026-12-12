// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cql/CoreServices.hpp"

namespace cql {

struct CqlSharedServices : CqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CqlServices final
    : cursiv::LspServicesFor<CqlCoreServices, CqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cql
