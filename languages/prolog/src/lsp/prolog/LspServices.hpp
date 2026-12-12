// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "prolog/CoreServices.hpp"

namespace prolog {

struct PrologSharedServices : PrologSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PrologServices final
    : cursiv::LspServicesFor<PrologCoreServices, PrologSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace prolog
