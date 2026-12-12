// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gql/CoreServices.hpp"

namespace gql {

struct GqlSharedServices : GqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GqlServices final
    : cursiv::LspServicesFor<GqlCoreServices, GqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gql
