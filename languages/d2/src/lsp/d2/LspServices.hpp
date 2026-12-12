// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "d2/CoreServices.hpp"

namespace d2 {

struct D2SharedServices : D2SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct D2Services final
    : cursiv::LspServicesFor<D2CoreServices, D2SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace d2
