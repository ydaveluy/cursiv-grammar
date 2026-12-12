// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "graphql/CoreServices.hpp"

namespace graphql {

struct GraphqlSharedServices : GraphqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GraphqlServices final
    : cursiv::LspServicesFor<GraphqlCoreServices, GraphqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace graphql
