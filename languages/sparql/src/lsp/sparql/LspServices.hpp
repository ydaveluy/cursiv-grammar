// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sparql/CoreServices.hpp"

namespace sparql {

struct SparqlSharedServices : SparqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SparqlServices final
    : cursiv::LspServicesFor<SparqlCoreServices, SparqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sparql
