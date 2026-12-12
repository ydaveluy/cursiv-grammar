// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "suokif/CoreServices.hpp"

namespace suokif {

struct SuokifSharedServices : SuokifSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SuokifServices final
    : cursiv::LspServicesFor<SuokifCoreServices, SuokifSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace suokif
