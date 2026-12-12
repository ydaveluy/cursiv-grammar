// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "rego/CoreServices.hpp"

namespace rego {

struct RegoSharedServices : RegoSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RegoServices final
    : cursiv::LspServicesFor<RegoCoreServices, RegoSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace rego
