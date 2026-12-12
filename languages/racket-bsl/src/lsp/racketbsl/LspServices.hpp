// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "racketbsl/CoreServices.hpp"

namespace racketbsl {

struct RacketBslSharedServices : RacketBslSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RacketBslServices final
    : cursiv::LspServicesFor<RacketBslCoreServices, RacketBslSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace racketbsl
