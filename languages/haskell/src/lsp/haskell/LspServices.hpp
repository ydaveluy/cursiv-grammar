// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "haskell/CoreServices.hpp"

namespace haskell {

struct HaskellSharedServices : HaskellSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct HaskellServices final
    : cursiv::LspServicesFor<HaskellCoreServices, HaskellSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace haskell
