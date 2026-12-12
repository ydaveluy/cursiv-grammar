// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "ini/CoreServices.hpp"

namespace ini {

struct IniSharedServices : IniSharedCoreServices, cursiv::SharedLspServices {};

struct IniServices final
    : cursiv::LspServicesFor<IniCoreServices, IniSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace ini
