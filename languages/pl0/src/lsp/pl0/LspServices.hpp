// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "pl0/CoreServices.hpp"

namespace pl0 {

struct Pl0SharedServices : Pl0SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Pl0Services final
    : cursiv::LspServicesFor<Pl0CoreServices, Pl0SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace pl0
