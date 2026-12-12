// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "csharp/CoreServices.hpp"

namespace csharp {

struct CSharpSharedServices : CSharpSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CSharpServices final
    : cursiv::LspServicesFor<CSharpCoreServices, CSharpSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace csharp
