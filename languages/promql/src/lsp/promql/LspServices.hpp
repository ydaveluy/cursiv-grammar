// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "promql/CoreServices.hpp"

namespace promql {

struct PromqlSharedServices : PromqlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PromqlServices final
    : cursiv::LspServicesFor<PromqlCoreServices, PromqlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace promql
