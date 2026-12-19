// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "clu/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace clu {

struct CluSharedServices : CluSharedCoreServices, cursiv::SharedLspServices {};

struct CluServices final
    : cursiv::LspServicesFor<CluCoreServices, CluSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace clu
