// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "webidl/CoreServices.hpp"

namespace webidl {

struct WebidlSharedServices : WebidlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct WebidlServices final
    : cursiv::LspServicesFor<WebidlCoreServices, WebidlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace webidl
