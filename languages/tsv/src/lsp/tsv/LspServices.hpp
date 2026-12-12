// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "tsv/CoreServices.hpp"

namespace tsv {

struct TsvSharedServices : TsvSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TsvServices final
    : cursiv::LspServicesFor<TsvCoreServices, TsvSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace tsv
