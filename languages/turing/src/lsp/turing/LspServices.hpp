// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "turing/CoreServices.hpp"

namespace turing {

struct TuringSharedServices : TuringSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TuringServices final
    : cursiv::LspServicesFor<TuringCoreServices, TuringSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace turing
