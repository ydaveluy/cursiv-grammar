// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "limbo/CoreServices.hpp"

namespace limbo {

struct LimboSharedServices : LimboSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LimboServices final
    : cursiv::LspServicesFor<LimboCoreServices, LimboSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace limbo
