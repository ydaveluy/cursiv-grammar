// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "awk/CoreServices.hpp"

namespace awk {

struct AwkSharedServices : AwkSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct AwkServices final
    : cursiv::LspServicesFor<AwkCoreServices, AwkSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace awk
