// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "quakemap/CoreServices.hpp"

namespace quakemap {

struct QuakemapSharedServices : QuakemapSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct QuakemapServices final
    : cursiv::LspServicesFor<QuakemapCoreServices, QuakemapSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace quakemap
