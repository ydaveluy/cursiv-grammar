// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "cypher/CoreServices.hpp"

namespace cypher {

struct CypherSharedServices : CypherSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CypherServices final
    : cursiv::LspServicesFor<CypherCoreServices, CypherSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace cypher
