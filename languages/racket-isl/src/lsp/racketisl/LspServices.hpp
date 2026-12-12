// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "racketisl/CoreServices.hpp"

namespace racketisl {

struct RacketIslSharedServices : RacketIslSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RacketIslServices final
    : cursiv::LspServicesFor<RacketIslCoreServices, RacketIslSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace racketisl
