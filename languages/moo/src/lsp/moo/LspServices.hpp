// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "moo/CoreServices.hpp"

namespace moo {

struct MooSharedServices : MooSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MooServices final
    : cursiv::LspServicesFor<MooCoreServices, MooSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace moo
