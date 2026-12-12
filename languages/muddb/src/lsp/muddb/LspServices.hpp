// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "muddb/CoreServices.hpp"

namespace muddb {

struct MuddbSharedServices : MuddbSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MuddbServices final
    : cursiv::LspServicesFor<MuddbCoreServices, MuddbSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace muddb
