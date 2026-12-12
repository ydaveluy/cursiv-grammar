// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "typescript/CoreServices.hpp"

namespace typescript {

struct TypeScriptSharedServices : TypeScriptSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TypeScriptServices final
    : cursiv::LspServicesFor<TypeScriptCoreServices, TypeScriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace typescript
