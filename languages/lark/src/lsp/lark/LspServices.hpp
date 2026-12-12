// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lark/CoreServices.hpp"

namespace lark {

struct LarkSharedServices : LarkSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LarkServices final
    : cursiv::LspServicesFor<LarkCoreServices, LarkSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lark
