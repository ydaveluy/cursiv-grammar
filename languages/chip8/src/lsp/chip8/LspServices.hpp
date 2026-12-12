// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "chip8/CoreServices.hpp"

namespace chip8 {

struct Chip8SharedServices : Chip8SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Chip8Services final
    : cursiv::LspServicesFor<Chip8CoreServices, Chip8SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace chip8
