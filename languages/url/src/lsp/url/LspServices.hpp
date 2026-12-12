// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "url/CoreServices.hpp"

namespace url {

struct UrlSharedServices : UrlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct UrlServices final
    : cursiv::LspServicesFor<UrlCoreServices, UrlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace url
