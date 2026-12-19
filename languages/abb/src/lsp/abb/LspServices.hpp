// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "abb/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace abb {

struct AbbSharedServices : AbbSharedCoreServices, cursiv::SharedLspServices {};

struct AbbServices final
    : cursiv::LspServicesFor<AbbCoreServices, AbbSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace abb
