// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "spass/CoreServices.hpp"

namespace spass {

struct SpassSharedServices : SpassSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SpassServices final
    : cursiv::LspServicesFor<SpassCoreServices, SpassSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace spass
