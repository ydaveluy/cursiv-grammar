// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "html/CoreServices.hpp"

namespace html {

struct HtmlSharedServices : HtmlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct HtmlServices final
    : cursiv::LspServicesFor<HtmlCoreServices, HtmlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace html
