// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "morsecode/CoreServices.hpp"

namespace morsecode {

struct MorsecodeSharedServices : MorsecodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct MorsecodeServices final
    : cursiv::LspServicesFor<MorsecodeCoreServices, MorsecodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace morsecode
