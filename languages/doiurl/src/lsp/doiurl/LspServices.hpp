// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "doiurl/CoreServices.hpp"

namespace doiurl {

struct DoiurlSharedServices : DoiurlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DoiurlServices final
    : cursiv::LspServicesFor<DoiurlCoreServices, DoiurlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace doiurl
