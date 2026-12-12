// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "http/CoreServices.hpp"

namespace http {

struct HttpSharedServices : HttpSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct HttpServices final
    : cursiv::LspServicesFor<HttpCoreServices, HttpSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace http
