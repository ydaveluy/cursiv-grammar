// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fen/CoreServices.hpp"

namespace fen {

struct FenSharedServices : FenSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FenServices final
    : cursiv::LspServicesFor<FenCoreServices, FenSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fen
