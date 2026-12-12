// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "javascript/CoreServices.hpp"

namespace javascript {

struct JavaScriptSharedServices : JavaScriptSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct JavaScriptServices final
    : cursiv::LspServicesFor<JavaScriptCoreServices, JavaScriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace javascript
