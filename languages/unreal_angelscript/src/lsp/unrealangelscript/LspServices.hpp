// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "unrealangelscript/CoreServices.hpp"

namespace unrealangelscript {

struct UnrealAngelscriptSharedServices : UnrealAngelscriptSharedCoreServices,
                                         cursiv::SharedLspServices {};

struct UnrealAngelscriptServices final
    : cursiv::LspServicesFor<UnrealAngelscriptCoreServices,
                             UnrealAngelscriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace unrealangelscript
