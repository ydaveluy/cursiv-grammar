// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "dice/CoreServices.hpp"

namespace dice {

struct DiceSharedServices : DiceSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DiceServices final
    : cursiv::LspServicesFor<DiceCoreServices, DiceSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace dice
