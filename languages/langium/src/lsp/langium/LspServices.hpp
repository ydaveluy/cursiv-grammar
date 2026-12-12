// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "langium/CoreServices.hpp"

namespace langium {

struct LangiumSharedServices : LangiumSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LangiumServices final
    : cursiv::LspServicesFor<LangiumCoreServices, LangiumSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace langium
