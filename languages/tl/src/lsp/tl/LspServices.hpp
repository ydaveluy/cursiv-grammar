// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tl/CoreServices.hpp"

namespace tl {

struct TlSharedServices : TlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TlServices final
    : cursiv::LspServicesFor<TlCoreServices, TlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tl
