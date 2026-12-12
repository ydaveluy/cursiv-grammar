// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pgn/CoreServices.hpp"

namespace pgn {

struct PgnSharedServices : PgnSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PgnServices final
    : cursiv::LspServicesFor<PgnCoreServices, PgnSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pgn
