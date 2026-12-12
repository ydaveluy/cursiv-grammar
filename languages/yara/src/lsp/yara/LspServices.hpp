// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "yara/CoreServices.hpp"

namespace yara {

struct YaraSharedServices : YaraSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct YaraServices final
    : cursiv::LspServicesFor<YaraCoreServices, YaraSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace yara
