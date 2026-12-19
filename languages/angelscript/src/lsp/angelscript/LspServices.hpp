// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "angelscript/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace angelscript {

struct AngelscriptSharedServices : AngelscriptSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct AngelscriptServices final
    : cursiv::LspServicesFor<AngelscriptCoreServices,
                             AngelscriptSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace angelscript
