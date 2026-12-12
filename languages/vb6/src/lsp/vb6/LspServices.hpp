// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "vb6/CoreServices.hpp"

namespace vb6 {

struct Vb6SharedServices : Vb6SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Vb6Services final
    : cursiv::LspServicesFor<Vb6CoreServices, Vb6SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace vb6
